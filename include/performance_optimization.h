#pragma once

#include <vector>
#include <array>
#include <atomic>
#include <memory>
#include <chrono>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <functional>
#include <immintrin.h> // For SIMD intrinsics
#include <x86intrin.h>

namespace hft_voter {

// SIMD-optimized vector operations
class SIMDVector {
private:
    std::vector<double> data;
    static constexpr size_t SIMD_WIDTH = 4; // AVX2 can handle 4 doubles
    
public:
    SIMDVector() = default;
    SIMDVector(size_t size) : data(size) {}
    SIMDVector(const std::vector<double>& values) : data(values) {}
    
    // SIMD operations
    SIMDVector operator+(const SIMDVector& other) const;
    SIMDVector operator-(const SIMDVector& other) const;
    SIMDVector operator*(const SIMDVector& other) const;
    SIMDVector operator/(const SIMDVector& other) const;
    
    // Scalar operations
    SIMDVector operator+(double scalar) const;
    SIMDVector operator-(double scalar) const;
    SIMDVector operator*(double scalar) const;
    SIMDVector operator/(double scalar) const;
    
    // Statistical operations
    double sum() const;
    double mean() const;
    double variance() const;
    double standardDeviation() const;
    double dotProduct(const SIMDVector& other) const;
    
    // Utility
    size_t size() const;
    double& operator[](size_t index);
    const double& operator[](size_t index) const;
    void resize(size_t new_size);
    void clear();
    
    // Access to underlying data
    const std::vector<double>& getData() const;
    std::vector<double>& getData();
};

// High-performance memory allocator with custom alignment
class AlignedMemoryAllocator {
private:
    static constexpr size_t DEFAULT_ALIGNMENT = 64; // Cache line size
    static constexpr size_t POOL_SIZE = 1024 * 1024; // 1MB pool
    
    struct Block {
        void* ptr;
        size_t size;
        bool is_free;
        Block* next;
    };
    
    std::array<char, POOL_SIZE> memory_pool;
    Block* free_list;
    std::mutex allocator_mtx;
    
public:
    AlignedMemoryAllocator();
    ~AlignedMemoryAllocator();
    
    void* allocate(size_t size, size_t alignment = DEFAULT_ALIGNMENT);
    void deallocate(void* ptr);
    void* reallocate(void* ptr, size_t new_size, size_t alignment = DEFAULT_ALIGNMENT);
    
    // Statistics
    size_t getAllocatedBytes() const;
    size_t getFreeBytes() const;
    size_t getTotalBytes() const;
    void reset();
    
private:
    Block* findFreeBlock(size_t size);
    void splitBlock(Block* block, size_t size);
    void mergeFreeBlocks();
};

// Lock-free hash table for ultra-fast lookups
template<typename Key, typename Value>
class LockFreeHashTable {
private:
    struct Node {
        Key key;
        Value value;
        std::atomic<Node*> next;
        std::atomic<bool> marked_for_deletion{false};
        
        Node(const Key& k, const Value& v) : key(k), value(v), next(nullptr) {}
    };
    
    static constexpr size_t DEFAULT_SIZE = 1024;
    std::vector<std::atomic<Node*>> buckets;
    std::atomic<size_t> size{0};
    AlignedMemoryAllocator allocator;
    
public:
    LockFreeHashTable(size_t bucket_count = DEFAULT_SIZE);
    ~LockFreeHashTable();
    
    bool insert(const Key& key, const Value& value);
    bool find(const Key& key, Value& value) const;
    bool remove(const Key& key);
    size_t getSize() const;
    void clear();
    
private:
    size_t hash(const Key& key) const;
    Node* createNode(const Key& key, const Value& value);
    void deleteNode(Node* node);
};

// High-frequency timer with nanosecond precision
class HighFrequencyTimer {
private:
    std::chrono::high_resolution_clock::time_point start_time;
    std::atomic<uint64_t> total_measurements{0};
    std::atomic<uint64_t> total_time_ns{0};
    
public:
    void start();
    uint64_t stop(); // Returns elapsed nanoseconds
    uint64_t lap(); // Returns elapsed nanoseconds and restarts timer
    
    // Statistics
    double getAverageTime() const; // In nanoseconds
    uint64_t getTotalMeasurements() const;
    uint64_t getTotalTime() const;
    void reset();
};

// Performance profiler for micro-benchmarking
class PerformanceProfiler {
private:
    struct ProfileEntry {
        std::string function_name;
        std::chrono::nanoseconds total_time;
        uint64_t call_count;
        std::chrono::nanoseconds min_time;
        std::chrono::nanoseconds max_time;
        std::vector<std::chrono::nanoseconds> recent_times;
    };
    
    std::map<std::string, ProfileEntry> profiles;
    mutable std::shared_mutex profiles_mtx;
    
    static constexpr size_t RECENT_TIMES_SIZE = 100;
    
public:
    void startProfile(const std::string& function_name);
    void endProfile(const std::string& function_name);
    
    // Statistics
    double getAverageTime(const std::string& function_name) const;
    uint64_t getCallCount(const std::string& function_name) const;
    std::chrono::nanoseconds getMinTime(const std::string& function_name) const;
    std::chrono::nanoseconds getMaxTime(const std::string& function_name) const;
    double getStandardDeviation(const std::string& function_name) const;
    
    // Reporting
    void generateReport(std::ostream& os) const;
    std::string getFunctionSummary(const std::string& function_name) const;
    void exportToCSV(const std::string& filename) const;
    
    // Analysis
    std::vector<std::string> getSlowestFunctions(size_t count = 10) const;
    std::vector<std::string> getMostCalledFunctions(size_t count = 10) const;
    void clear();
    
private:
    void updateRecentTimes(ProfileEntry& entry, std::chrono::nanoseconds time);
};

// RAII profiler for automatic timing
class ScopedProfiler {
private:
    std::string function_name;
    std::chrono::high_resolution_clock::time_point start_time;
    PerformanceProfiler& profiler;
    
public:
    ScopedProfiler(const std::string& name, PerformanceProfiler& prof);
    ~ScopedProfiler();
};

// Cache-optimized data structures
class CacheOptimizedVector {
private:
    static constexpr size_t CACHE_LINE_SIZE = 64;
    static constexpr size_t ELEMENTS_PER_CACHE_LINE = CACHE_LINE_SIZE / sizeof(double);
    
    std::vector<double> data;
    size_t capacity;
    
public:
    CacheOptimizedVector(size_t initial_capacity = 1024);
    
    void push_back(double value);
    void insert(size_t index, double value);
    void erase(size_t index);
    double& operator[](size_t index);
    const double& operator[](size_t index) const;
    
    // Cache-friendly operations
    void prefetch(size_t index) const;
    void prefetchRange(size_t start_index, size_t end_index) const;
    
    // Bulk operations
    void fill(double value);
    void copyFrom(const CacheOptimizedVector& other);
    void addScalar(double scalar);
    void multiplyScalar(double scalar);
    
    size_t size() const;
    size_t getCapacity() const;
    void reserve(size_t new_capacity);
    void shrink_to_fit();
    void clear();
    
private:
    void ensureCapacity(size_t required_capacity);
    void reallocate(size_t new_capacity);
};

// Memory-mapped file for large data sets
class MemoryMappedFile {
private:
    void* mapped_memory;
    size_t file_size;
    int file_descriptor;
    std::string filename;
    
public:
    MemoryMappedFile(const std::string& filename, size_t size);
    ~MemoryMappedFile();
    
    void* getMemory();
    const void* getMemory() const;
    size_t getSize() const;
    
    void sync();
    void unmap();
    void remap();
    
private:
    bool createFile();
    bool mapFile();
    void unmapFile();
};

// NUMA-aware memory allocation
class NUMAAllocator {
private:
    static constexpr size_t NUM_NUMA_NODES = 4; // Typical for modern systems
    
    struct NUMAZone {
        std::vector<char> memory;
        std::atomic<size_t> allocated_bytes{0};
        std::mutex zone_mtx;
    };
    
    std::array<NUMAZone, NUM_NUMA_NODES> numa_zones;
    
public:
    NUMAAllocator();
    
    void* allocate(size_t size, int numa_node = -1);
    void deallocate(void* ptr, int numa_node = -1);
    
    // NUMA operations
    int getNUMANode(void* ptr) const;
    void migrateToNUMA(void* ptr, int target_numa_node);
    void bindToNUMA(int numa_node);
    
    // Statistics
    size_t getAllocatedBytes(int numa_node = -1) const;
    std::vector<size_t> getAllocatedBytesPerNode() const;
    
private:
    int detectNUMANode(void* ptr) const;
    void* allocateOnNUMA(size_t size, int numa_node);
};

// Comprehensive performance optimization manager
class PerformanceOptimizer {
private:
    AlignedMemoryAllocator aligned_allocator;
    NUMAAllocator numa_allocator;
    PerformanceProfiler profiler;
    
    // Optimization settings
    bool simd_enabled;
    bool cache_optimization_enabled;
    bool numa_aware_enabled;
    bool lock_free_enabled;
    
    // Performance metrics
    std::atomic<uint64_t> total_operations{0};
    std::atomic<uint64_t> cache_hits{0};
    std::atomic<uint64_t> cache_misses{0};
    std::atomic<uint64_t> simd_operations{0};
    
public:
    PerformanceOptimizer();
    
    // Configuration
    void enableSIMD(bool enable = true);
    void enableCacheOptimization(bool enable = true);
    void enableNUMAwareness(bool enable = true);
    void enableLockFreeOperations(bool enable = true);
    
    // Memory management
    void* allocateAligned(size_t size, size_t alignment = 64);
    void deallocateAligned(void* ptr);
    void* allocateNUMA(size_t size, int numa_node = -1);
    void deallocateNUMA(void* ptr, int numa_node = -1);
    
    // Profiling
    ScopedProfiler profile(const std::string& function_name);
    void generatePerformanceReport(std::ostream& os) const;
    
    // SIMD operations
    SIMDVector createSIMDVector(size_t size);
    SIMDVector createSIMDVector(const std::vector<double>& data);
    
    // Cache optimization
    CacheOptimizedVector createCacheOptimizedVector(size_t size);
    void prefetchData(const void* ptr, size_t size);
    
    // Performance monitoring
    double getCacheHitRate() const;
    uint64_t getSIMDOperationsCount() const;
    uint64_t getTotalOperationsCount() const;
    
    // Integration
    AlignedMemoryAllocator& getAllocator();
    PerformanceProfiler& getProfiler();
    NUMAAllocator& getNUMAAllocator();
    
private:
    void initializeOptimizations();
    void updateCacheStats(bool hit);
    void recordSIMDOperation();
    void recordOperation();
};

} // namespace hft_voter
