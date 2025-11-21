#include "include/voter_registry.h"
#include "include/analytics_engine.h"
#include <cstring>
#include <algorithm>

namespace hft_voter {

// BloomFilter implementation
void BloomFilter::add(const std::string& key) {
    for (size_t i = 0; i < NUM_HASHES; ++i) {
        size_t hash = hashers[i](key) % FILTER_SIZE;
        bits.set(hash);
    }
}

bool BloomFilter::mightContain(const std::string& key) const {
    for (size_t i = 0; i < NUM_HASHES; ++i) {
        size_t hash = hashers[i](key) % FILTER_SIZE;
        if (!bits.test(hash)) {
            return false;
        }
    }
    return true;
}

void BloomFilter::clear() {
    bits.reset();
}

double BloomFilter::getFalsePositiveRate() const {
    // Approximate false positive rate calculation
    double m = FILTER_SIZE;
    double n = bits.count();
    double k = NUM_HASHES;
    return std::pow(1 - std::exp(-k * n / m), k);
}

// LockFreeRingBuffer implementation
template<typename T, size_t Size>
bool LockFreeRingBuffer<T, Size>::push(const T& item) {
    size_t current_tail = tail.load();
    size_t next_tail = (current_tail + 1) % Size;
    
    if (next_tail == head.load()) {
        return false; // Buffer is full
    }
    
    buffer[current_tail] = item;
    tail.store(next_tail);
    return true;
}

template<typename T, size_t Size>
bool LockFreeRingBuffer<T, Size>::pop(T& item) {
    size_t current_head = head.load();
    
    if (current_head == tail.load()) {
        return false; // Buffer is empty
    }
    
    item = buffer[current_head];
    head.store((current_head + 1) % Size);
    return true;
}

template<typename T, size_t Size>
bool LockFreeRingBuffer<T, Size>::empty() const {
    return head.load() == tail.load();
}

template<typename T, size_t Size>
bool LockFreeRingBuffer<T, Size>::full() const {
    size_t current_tail = tail.load();
    size_t next_tail = (current_tail + 1) % Size;
    return next_tail == head.load();
}

template<typename T, size_t Size>
size_t LockFreeRingBuffer<T, Size>::size() const {
    size_t current_head = head.load();
    size_t current_tail = tail.load();
    return (current_tail - current_head + Size) % Size;
}

// MemoryPool implementation
MemoryPool::MemoryPool() {
    // Initialize free list
    for (size_t i = 0; i < POOL_SIZE - 1; ++i) {
        blocks[i].next = &blocks[i + 1];
    }
    blocks[POOL_SIZE - 1].next = nullptr;
    free_list.store(&blocks[0]);
}

void* MemoryPool::allocate() {
    Block* block = free_list.load();
    if (!block) {
        return nullptr; // Pool exhausted
    }
    
    while (!free_list.compare_exchange_weak(block, block->next)) {
        if (!block) {
            return nullptr;
        }
    }
    
    allocated_count.fetch_add(1);
    return block->data;
}

void MemoryPool::deallocate(void* ptr) {
    if (!ptr) return;
    
    Block* block = reinterpret_cast<Block*>(
        static_cast<char*>(ptr) - offsetof(Block, data)
    );
    
    Block* current_head = free_list.load();
    do {
        block->next = current_head;
    } while (!free_list.compare_exchange_weak(current_head, block));
    
    allocated_count.fetch_sub(1);
}

size_t MemoryPool::getAllocatedCount() const {
    return allocated_count.load();
}

size_t MemoryPool::getFreeBytes() const {
    return (POOL_SIZE - allocated_count.load()) * BLOCK_SIZE;
}

size_t MemoryPool::getTotalBytes() const {
    return POOL_SIZE * BLOCK_SIZE;
}

void MemoryPool::reset() {
    // Rebuild free list
    for (size_t i = 0; i < POOL_SIZE - 1; ++i) {
        blocks[i].next = &blocks[i + 1];
    }
    blocks[POOL_SIZE - 1].next = nullptr;
    free_list.store(&blocks[0]);
    allocated_count.store(0);
}

// VoterRegistry implementation
VoterRegistry::VoterRegistry() {
    // analytics, security, and ml_predictor should be set via setter methods
    // analytics = std::make_shared<AnalyticsEngine>();
    // security = std::make_shared<SecurityManager>();
    // ml_predictor = std::make_shared<MLPredictor>();
    
    background_processor = std::thread(&VoterRegistry::backgroundProcessing, this);
}

VoterRegistry::~VoterRegistry() {
    should_stop.store(true);
    cv.notify_all();
    if (background_processor.joinable()) {
        background_processor.join();
    }
}

bool VoterRegistry::insert(const std::string& id, const std::string& name, const std::string& addr, 
                          int age, char gender, const std::string& email, const std::string& phone) {
    std::unique_lock<std::shared_timed_mutex> lock(mtx);
    
    if (index.count(id)) {
        return false;
    }
    
    auto voter = std::make_shared<Voter>(id, name, addr, age, gender, email, phone);
    index[id] = voter;
    bloom_filter.add(id);
    
    if (!head) {
        head = tail = voter;
    } else {
        tail->next = voter;
        voter->prev = tail;
        tail = voter;
    }
    
    size.fetch_add(1);
    
    // Record analytics
    if (analytics) {
        analytics->recordRegistration(id, std::chrono::microseconds(50));
    }
    
    return true;
}

std::shared_ptr<Voter> VoterRegistry::find(const std::string& id) const {
    std::shared_lock<std::shared_timed_mutex> lock(mtx);
    
    // Quick negative lookup with bloom filter
    if (!bloom_filter.mightContain(id)) {
        return nullptr;
    }
    
    auto it = index.find(id);
    return (it != index.end()) ? it->second : nullptr;
}

bool VoterRegistry::remove(const std::string& id) {
    std::unique_lock<std::shared_timed_mutex> lock(mtx);
    
    auto it = index.find(id);
    if (it == index.end()) {
        return false;
    }
    
    auto voter = it->second;
    
    if (voter->prev) {
        voter->prev->next = voter->next;
    } else {
        head = voter->next;
    }
    
    if (voter->next) {
        voter->next->prev = voter->prev;
    } else {
        tail = voter->prev;
    }
    
    index.erase(it);
    size.fetch_sub(1);
    
    return true;
}

bool VoterRegistry::update(const std::string& id, const std::function<void(Voter&)>& updater) {
    std::unique_lock<std::shared_timed_mutex> lock(mtx);
    
    auto it = index.find(id);
    if (it == index.end()) {
        return false;
    }
    
    updater(*it->second);
    return true;
}

std::vector<bool> VoterRegistry::batchInsert(const std::vector<Voter>& voters) {
    std::vector<bool> results;
    results.reserve(voters.size());
    
    std::unique_lock<std::shared_timed_mutex> lock(mtx);
    
    for (const auto& voter : voters) {
        if (index.count(voter.id)) {
            results.push_back(false);
        } else {
            auto voter_ptr = std::make_shared<Voter>(voter);
            index[voter.id] = voter_ptr;
            bloom_filter.add(voter.id);
            
            if (!head) {
                head = tail = voter_ptr;
            } else {
                tail->next = voter_ptr;
                voter_ptr->prev = tail;
                tail = voter_ptr;
            }
            
            size.fetch_add(1);
            results.push_back(true);
        }
    }
    
    return results;
}

std::vector<std::shared_ptr<Voter>> VoterRegistry::batchFind(const std::vector<std::string>& ids) const {
    std::vector<std::shared_ptr<Voter>> results;
    results.reserve(ids.size());
    
    std::shared_lock<std::shared_timed_mutex> lock(mtx);
    
    for (const auto& id : ids) {
        if (!bloom_filter.mightContain(id)) {
            results.push_back(nullptr);
        } else {
            auto it = index.find(id);
            results.push_back((it != index.end()) ? it->second : nullptr);
        }
    }
    
    return results;
}

std::vector<std::shared_ptr<Voter>> VoterRegistry::findByAgeRange(int min_age, int max_age) const {
    std::vector<std::shared_ptr<Voter>> results;
    
    std::shared_lock<std::shared_timed_mutex> lock(mtx);
    auto current = head;
    
    while (current) {
        if (current->age >= min_age && current->age <= max_age) {
            results.push_back(current);
        }
        current = current->next;
    }
    
    return results;
}

std::vector<std::shared_ptr<Voter>> VoterRegistry::findByLocation(const std::string& location_pattern) const {
    std::vector<std::shared_ptr<Voter>> results;
    
    std::shared_lock<std::shared_timed_mutex> lock(mtx);
    auto current = head;
    
    while (current) {
        if (current->address.find(location_pattern) != std::string::npos) {
            results.push_back(current);
        }
        current = current->next;
    }
    
    return results;
}

std::vector<std::shared_ptr<Voter>> VoterRegistry::findSuspiciousVoters() const {
    std::vector<std::shared_ptr<Voter>> results;
    
    std::shared_lock<std::shared_timed_mutex> lock(mtx);
    auto current = head;
    
    while (current) {
        if (current->trust_score < 0.5) {
            results.push_back(current);
        }
        current = current->next;
    }
    
    return results;
}

void VoterRegistry::persistToDisk(const std::string& filename, bool compress, bool encrypt) const {
    std::shared_lock<std::shared_timed_mutex> lock(mtx);
    
    std::ofstream file(filename, std::ios::binary);
    if (!file) {
        throw std::runtime_error("Failed to open file for writing: " + filename);
    }
    
    auto current = head;
    while (current) {
        // Write voter data
        size_t id_len = current->id.length();
        size_t name_len = current->name.length();
        size_t addr_len = current->address.length();
        size_t email_len = current->email.length();
        size_t phone_len = current->phone.length();
        
        file.write(reinterpret_cast<const char*>(&id_len), sizeof(id_len));
        file.write(current->id.c_str(), id_len);
        
        file.write(reinterpret_cast<const char*>(&name_len), sizeof(name_len));
        file.write(current->name.c_str(), name_len);
        
        file.write(reinterpret_cast<const char*>(&addr_len), sizeof(addr_len));
        file.write(current->address.c_str(), addr_len);
        
        file.write(reinterpret_cast<const char*>(&email_len), sizeof(email_len));
        file.write(current->email.c_str(), email_len);
        
        file.write(reinterpret_cast<const char*>(&phone_len), sizeof(phone_len));
        file.write(current->phone.c_str(), phone_len);
        
        file.write(reinterpret_cast<const char*>(&current->age), sizeof(current->age));
        file.write(&current->gender, sizeof(current->gender));
        file.write(reinterpret_cast<const char*>(&current->trust_score), sizeof(current->trust_score));
        
        current = current->next;
    }
}

void VoterRegistry::loadFromDisk(const std::string& filename) {
    std::unique_lock<std::shared_timed_mutex> lock(mtx);
    
    std::ifstream file(filename, std::ios::binary);
    if (!file) {
        return;
    }
    
    clear();
    
    while (file) {
        size_t id_len, name_len, addr_len, email_len, phone_len;
        
        if (!file.read(reinterpret_cast<char*>(&id_len), sizeof(id_len))) {
            break;
        }
        
        std::string id(id_len, '\0');
        file.read(&id[0], id_len);
        
        file.read(reinterpret_cast<char*>(&name_len), sizeof(name_len));
        std::string name(name_len, '\0');
        file.read(&name[0], name_len);
        
        file.read(reinterpret_cast<char*>(&addr_len), sizeof(addr_len));
        std::string addr(addr_len, '\0');
        file.read(&addr[0], addr_len);
        
        file.read(reinterpret_cast<char*>(&email_len), sizeof(email_len));
        std::string email(email_len, '\0');
        file.read(&email[0], email_len);
        
        file.read(reinterpret_cast<char*>(&phone_len), sizeof(phone_len));
        std::string phone(phone_len, '\0');
        file.read(&phone[0], phone_len);
        
        int age;
        char gender;
        double trust_score;
        
        file.read(reinterpret_cast<char*>(&age), sizeof(age));
        file.read(&gender, sizeof(gender));
        file.read(reinterpret_cast<char*>(&trust_score), sizeof(trust_score));
        
        auto voter = std::make_shared<Voter>(id, name, addr, age, gender, email, phone);
        voter->trust_score = trust_score;
        
        index[id] = voter;
        bloom_filter.add(id);
        
        if (!head) {
            head = tail = voter;
        } else {
            tail->next = voter;
            voter->prev = tail;
            tail = voter;
        }
        
        size.fetch_add(1);
    }
}

int VoterRegistry::getSize() const {
    return size.load();
}

void VoterRegistry::clear() {
    head = tail = nullptr;
    index.clear();
    bloom_filter.clear();
    size.store(0);
}

void VoterRegistry::optimize() {
    // Defragment and optimize data structures
    std::unique_lock<std::shared_timed_mutex> lock(mtx);
    
    // Rebuild bloom filter
    bloom_filter.clear();
    auto current = head;
    while (current) {
        bloom_filter.add(current->id);
        current = current->next;
    }
}

void VoterRegistry::setAnalyticsEngine(std::shared_ptr<AnalyticsEngine> engine) {
    analytics = engine;
}

void VoterRegistry::setSecurityManager(std::shared_ptr<SecurityManager> manager) {
    security = manager;
}

void VoterRegistry::setMLPredictor(std::shared_ptr<MLPredictor> predictor) {
    ml_predictor = predictor;
}

void VoterRegistry::backgroundProcessing() {
    while (!should_stop.load()) {
        std::unique_lock<std::mutex> lock(cv_mutex);
        cv.wait_for(lock, std::chrono::milliseconds(100), [this] { return should_stop.load(); });
        
        if (!should_stop.load()) {
            processOperationQueue();
        }
    }
}

void VoterRegistry::processOperationQueue() {
    std::string operation;
    while (operation_queue.pop(operation)) {
        // Process queued operations
        // This would handle background tasks like analytics updates, ML predictions, etc.
    }
}

} // namespace hft_voter
