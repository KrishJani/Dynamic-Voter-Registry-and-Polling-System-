#pragma once

#include <iostream>
#include <string>
#include <fstream>
#include <memory>
#include <unordered_map>
#include <chrono>
#include <atomic>
#include <mutex>
#include <thread>
#include <vector>
#include <queue>
#include <bitset>
#include <random>
#include <algorithm>
#include <functional>
#include <future>
#include <condition_variable>
#include <shared_mutex>
#include <array>

namespace hft_voter {

// Forward declarations
class VoterRegistry;
class AnalyticsEngine;
class SecurityManager;
class DistributedNode;
class MLPredictor;
class PerformanceMonitor;

// Core voter data structure with enhanced fields
struct Voter {
    std::string id, name, address, email, phone;
    int age;
    char gender;
    std::chrono::system_clock::time_point registration_date;
    std::vector<std::string> voting_history;
    double trust_score;
    std::bitset<32> flags; // Various boolean flags
    
    std::shared_ptr<Voter> prev, next;
    
    Voter(const std::string& _id, const std::string& _name, const std::string& _addr, 
          int _age, char _gender, const std::string& _email = "", const std::string& _phone = "")
        : id(_id), name(_name), address(_addr), age(_age), gender(_gender), 
          email(_email), phone(_phone), registration_date(std::chrono::system_clock::now()),
          trust_score(1.0) {}
};

// Bloom filter for fast negative lookups
class BloomFilter {
private:
    static constexpr size_t FILTER_SIZE = 1000000;
    static constexpr size_t NUM_HASHES = 7;
    std::bitset<FILTER_SIZE> bits;
    std::array<std::hash<std::string>, NUM_HASHES> hashers;
    
public:
    void add(const std::string& key);
    bool mightContain(const std::string& key) const;
    void clear();
    double getFalsePositiveRate() const;
};

// Lock-free circular buffer for high-frequency operations
template<typename T, size_t Size>
class LockFreeRingBuffer {
private:
    std::array<T, Size> buffer;
    std::atomic<size_t> head{0};
    std::atomic<size_t> tail{0};
    
public:
    bool push(const T& item);
    bool pop(T& item);
    bool empty() const;
    bool full() const;
    size_t size() const;
};

// Custom memory pool allocator
class MemoryPool {
private:
    static constexpr size_t BLOCK_SIZE = 64;
    static constexpr size_t POOL_SIZE = 100000;
    
    struct Block {
        alignas(BLOCK_SIZE) char data[BLOCK_SIZE];
        Block* next;
    };
    
    std::array<Block, POOL_SIZE> blocks;
    std::atomic<Block*> free_list{nullptr};
    std::atomic<size_t> allocated_count{0};
    
public:
    MemoryPool();
    void* allocate();
    void deallocate(void* ptr);
    size_t getAllocatedCount() const;
    size_t getFreeBytes() const;
    size_t getTotalBytes() const;
    void reset();
};

// High-performance voter registry with advanced features
class VoterRegistry {
private:
    std::shared_ptr<Voter> head, tail;
    std::unordered_map<std::string, std::shared_ptr<Voter>> index;
    std::atomic<int> size{0};
    mutable std::shared_timed_mutex mtx; // Reader-writer lock (broader libstdc++ support)
    
    // Performance optimizations
    BloomFilter bloom_filter;
    MemoryPool memory_pool;
    LockFreeRingBuffer<std::string, 10000> operation_queue;
    
    // Analytics integration
    std::shared_ptr<AnalyticsEngine> analytics;
    std::shared_ptr<SecurityManager> security;
    std::shared_ptr<MLPredictor> ml_predictor;
    
    // Background processing
    std::thread background_processor;
    std::atomic<bool> should_stop{false};
    std::condition_variable cv;
    std::mutex cv_mutex;
    
public:
    VoterRegistry();
    ~VoterRegistry();
    
    // Core operations with enhanced performance
    bool insert(const std::string& id, const std::string& name, const std::string& addr, 
                int age, char gender, const std::string& email = "", const std::string& phone = "");
    std::shared_ptr<Voter> find(const std::string& id) const;
    bool remove(const std::string& id);
    bool update(const std::string& id, const std::function<void(Voter&)>& updater);
    
    // Batch operations for high throughput
    std::vector<bool> batchInsert(const std::vector<Voter>& voters);
    std::vector<std::shared_ptr<Voter>> batchFind(const std::vector<std::string>& ids) const;
    
    // Advanced queries
    std::vector<std::shared_ptr<Voter>> findByAgeRange(int min_age, int max_age) const;
    std::vector<std::shared_ptr<Voter>> findByLocation(const std::string& location_pattern) const;
    std::vector<std::shared_ptr<Voter>> findSuspiciousVoters() const;
    
    // Persistence with compression and encryption
    void persistToDisk(const std::string& filename, bool compress = true, bool encrypt = true) const;
    void loadFromDisk(const std::string& filename);
    
    // Performance metrics
    int getSize() const;
    void clear();
    void optimize(); // Defragment and optimize data structures
    
    // Integration points
    void setAnalyticsEngine(std::shared_ptr<AnalyticsEngine> engine);
    void setSecurityManager(std::shared_ptr<SecurityManager> manager);
    void setMLPredictor(std::shared_ptr<MLPredictor> predictor);
    
private:
    void backgroundProcessing();
    void processOperationQueue();
};

} // namespace hft_voter
