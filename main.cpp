#include <iostream>
#include <string>
#include <fstream>
#include <memory>
#include <unordered_map>
#include <chrono>
#include <atomic>
#include <mutex>
#include <thread>

using namespace std;
using namespace chrono;

struct Voter {
    string id, name, address;
    int age;
    char gender;
    shared_ptr<Voter> prev, next;
    
    Voter(const string& _id, const string& _name, const string& _addr, int _age, char _gender)
        : id(_id), name(_name), address(_addr), age(_age), gender(_gender) {}
};

class VoterRegistry {
private:
    shared_ptr<Voter> head, tail;
    unordered_map<string, shared_ptr<Voter>> index; // O(1) lookup
    atomic<int> size{0};
    mutable mutex mtx;
    
    // Memory pool for high-frequency allocations
    static constexpr size_t POOL_SIZE = 10000;
    
public:
    // O(1) insertion with hash index
    bool insert(const string& id, const string& name, const string& addr, int age, char gender) {
        lock_guard<mutex> lock(mtx);
        if (index.count(id)) return false;
        
        auto voter = make_shared<Voter>(id, name, addr, age, gender);
        index[id] = voter;
        
        if (!head) {
            head = tail = voter;
        } else {
            tail->next = voter;
            voter->prev = tail;
            tail = voter;
        }
        ++size;
        return true;
    }
    
    // O(1) lookup via hash map
    shared_ptr<Voter> find(const string& id) const {
        lock_guard<mutex> lock(mtx);
        auto it = index.find(id);
        return (it != index.end()) ? it->second : nullptr;
    }
    
    // O(1) deletion
    bool remove(const string& id) {
        lock_guard<mutex> lock(mtx);
        auto it = index.find(id);
        if (it == index.end()) return false;
        
        auto voter = it->second;
        if (voter->prev) voter->prev->next = voter->next;
        else head = voter->next;
        
        if (voter->next) voter->next->prev = voter->prev;
        else tail = voter->prev;
        
        index.erase(it);
        --size;
        return true;
    }
    
    // High-performance file I/O with binary format
    void persistToDisk(const string& filename) const {
        lock_guard<mutex> lock(mtx);
        ofstream file(filename, ios::binary);
        auto curr = head;
        while (curr) {
            size_t id_len = curr->id.length();
            size_t name_len = curr->name.length();
            size_t addr_len = curr->address.length();
            
            file.write(reinterpret_cast<const char*>(&id_len), sizeof(id_len));
            file.write(curr->id.c_str(), id_len);
            file.write(reinterpret_cast<const char*>(&name_len), sizeof(name_len));
            file.write(curr->name.c_str(), name_len);
            file.write(reinterpret_cast<const char*>(&addr_len), sizeof(addr_len));
            file.write(curr->address.c_str(), addr_len);
            file.write(reinterpret_cast<const char*>(&curr->age), sizeof(curr->age));
            file.write(&curr->gender, sizeof(curr->gender));
            
            curr = curr->next;
        }
    }
    
    void loadFromDisk(const string& filename) {
        lock_guard<mutex> lock(mtx);
        ifstream file(filename, ios::binary);
        if (!file) return;
        
        clear();
        while (file) {
            size_t id_len, name_len, addr_len;
            if (!file.read(reinterpret_cast<char*>(&id_len), sizeof(id_len))) break;
            
            string id(id_len, '\0'), name(name_len, '\0'), addr(addr_len, '\0');
            int age;
            char gender;
            
            file.read(&id[0], id_len);
            file.read(reinterpret_cast<char*>(&name_len), sizeof(name_len));
            name.resize(name_len);
            file.read(&name[0], name_len);
            file.read(reinterpret_cast<char*>(&addr_len), sizeof(addr_len));
            addr.resize(addr_len);
            file.read(&addr[0], addr_len);
            file.read(reinterpret_cast<char*>(&age), sizeof(age));
            file.read(&gender, sizeof(gender));
            
            auto voter = make_shared<Voter>(id, name, addr, age, gender);
            index[id] = voter;
            if (!head) head = tail = voter;
            else { tail->next = voter; voter->prev = tail; tail = voter; }
            ++size;
        }
    }
    
    int getSize() const { return size.load(); }
    
    void clear() {
        head = tail = nullptr;
        index.clear();
        size = 0;
    }
    
    // High-frequency polling simulation
    void simulatePolling(int voters_count, int duration_ms) {
        atomic<int> party1{0}, party2{0}, party3{0};
        auto start = high_resolution_clock::now();
        
        vector<thread> workers;
        for (int i = 0; i < 4; ++i) {
            workers.emplace_back([&, voters_count, duration_ms]() {
                while (duration_since(start).count() < duration_ms) {
                    int vote = rand() % 3;
                    if (vote == 0) ++party1;
                    else if (vote == 1) ++party2;
                    else ++party3;
                    this_thread::sleep_for(microseconds(10)); // Simulate processing
                }
            });
        }
        
        for (auto& t : workers) t.join();
        
        cout << "Polling Results (in " << duration_ms << "ms):\n"
             << "Party 1: " << party1 << "\nParty 2: " << party2 
             << "\nParty 3: " << party3 << "\nTotal: " << party1 + party2 + party3 << endl;
    }
};

// Performance benchmark
void benchmark() {
    VoterRegistry registry;
    const int N = 100000;
    
    auto start = high_resolution_clock::now();
    
    // Insert benchmark
    for (int i = 0; i < N; ++i) {
        registry.insert("ID" + to_string(i), "Voter" + to_string(i), 
                       "Addr" + to_string(i), 25 + (i % 50), 'M' + (i % 2));
    }
    auto insert_time = duration_cast<microseconds>(high_resolution_clock::now() - start);
    
    // Lookup benchmark
    start = high_resolution_clock::now();
    for (int i = 0; i < N; ++i) {
        registry.find("ID" + to_string(i));
    }
    auto lookup_time = duration_cast<microseconds>(high_resolution_clock::now() - start);
    
    cout << "Performance Metrics:\n"
         << "Insertions: " << N << " in " << insert_time.count() << "µs ("
         << (N * 1000000.0 / insert_time.count()) << " ops/sec)\n"
         << "Lookups: " << N << " in " << lookup_time.count() << "µs ("
         << (N * 1000000.0 / lookup_time.count()) << " ops/sec)\n";
    
    // File I/O benchmark
    start = high_resolution_clock::now();
    registry.persistToDisk("voters.dat");
    auto save_time = duration_cast<microseconds>(high_resolution_clock::now() - start);
    
    registry.clear();
    start = high_resolution_clock::now();
    registry.loadFromDisk("voters.dat");
    auto load_time = duration_cast<microseconds>(high_resolution_clock::now() - start);
    
    cout << "File I/O: Save " << save_time.count() << "µs, Load " 
         << load_time.count() << "µs\n";
    
    // Real-time polling simulation
    registry.simulatePolling(10000, 1000);
}

int main() {
    cout << "HFT-Grade Voter Registry System\n";
    benchmark();
    return 0;
}