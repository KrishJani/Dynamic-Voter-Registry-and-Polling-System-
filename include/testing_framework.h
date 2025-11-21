#pragma once

#include <string>
#include <vector>
#include <map>
#include <memory>
#include <chrono>
#include <atomic>
#include <mutex>
#include <thread>
#include <functional>
#include <fstream>
#include <sstream>
#include <iostream>
#include <random>
#include <algorithm>
#include <numeric>
#include <cmath>

namespace hft_voter {

// Test result structure
struct TestResult {
    std::string test_name;
    bool passed;
    std::string error_message;
    std::chrono::microseconds execution_time;
    std::map<std::string, std::string> metadata;
    
    TestResult() : passed(false), execution_time(0) {}
};

// Test suite base class
class TestSuite {
protected:
    std::string suite_name;
    std::vector<TestResult> test_results;
    mutable std::mutex results_mtx;
    
public:
    TestSuite(const std::string& name) : suite_name(name) {}
    virtual ~TestSuite() = default;
    
    // Test execution
    virtual void runAllTests() = 0;
    virtual void runTest(const std::string& test_name) = 0;
    
    // Test management
    virtual std::vector<std::string> getTestNames() const = 0;
    virtual void addTest(const std::string& name, const std::function<void()>& test_func) = 0;
    
    // Results
    const std::vector<TestResult>& getResults() const;
    std::vector<TestResult> getPassedTests() const;
    std::vector<TestResult> getFailedTests() const;
    double getPassRate() const;
    std::chrono::microseconds getTotalExecutionTime() const;
    
    // Reporting
    void generateReport(std::ostream& os) const;
    void exportResults(const std::string& filename) const;
    
protected:
    void recordTestResult(const TestResult& result);
    void assertTrue(bool condition, const std::string& message = "");
    void assertFalse(bool condition, const std::string& message = "");
    void assertEqual(const std::string& expected, const std::string& actual, const std::string& message = "");
    void assertNotEqual(const std::string& expected, const std::string& actual, const std::string& message = "");
    void assertThrows(const std::function<void()>& func, const std::string& message = "");
};

// Unit test suite for VoterRegistry
class VoterRegistryTestSuite : public TestSuite {
private:
    std::unique_ptr<VoterRegistry> registry;
    
public:
    VoterRegistryTestSuite();
    
    void runAllTests() override;
    void runTest(const std::string& test_name) override;
    std::vector<std::string> getTestNames() const override;
    void addTest(const std::string& name, const std::function<void()>& test_func) override;
    
private:
    void testInsertVoter();
    void testFindVoter();
    void testUpdateVoter();
    void testDeleteVoter();
    void testBatchOperations();
    void testConcurrentAccess();
    void testPersistence();
    void testPerformance();
    void testErrorHandling();
    void testDataIntegrity();
    
    void setupTestData();
    void cleanupTestData();
};

// Performance benchmark suite
class PerformanceBenchmarkSuite {
private:
    struct BenchmarkResult {
        std::string benchmark_name;
        std::chrono::microseconds execution_time;
        size_t operations_count;
        double operations_per_second;
        double memory_usage_mb;
        std::map<std::string, double> additional_metrics;
    };
    
    std::vector<BenchmarkResult> benchmark_results;
    mutable std::mutex results_mtx;
    
public:
    PerformanceBenchmarkSuite();
    
    // Benchmark execution
    void runAllBenchmarks();
    void runBenchmark(const std::string& benchmark_name);
    
    // Individual benchmarks
    void benchmarkVoterInsertion();
    void benchmarkVoterLookup();
    void benchmarkVoterUpdate();
    void benchmarkVoterDeletion();
    void benchmarkBatchOperations();
    void benchmarkConcurrentOperations();
    void benchmarkPersistence();
    void benchmarkAnalytics();
    void benchmarkMLPredictions();
    void benchmarkDistributedOperations();
    
    // Memory benchmarks
    void benchmarkMemoryUsage();
    void benchmarkMemoryAllocation();
    void benchmarkCachePerformance();
    
    // Network benchmarks
    void benchmarkNetworkLatency();
    void benchmarkThroughput();
    void benchmarkConcurrentConnections();
    
    // Results and reporting
    const std::vector<BenchmarkResult>& getResults() const;
    void generateBenchmarkReport(std::ostream& os) const;
    void exportBenchmarkResults(const std::string& filename) const;
    void compareWithBaseline(const std::string& baseline_file);
    
    // Utility
    std::vector<std::string> getBenchmarkNames() const;
    BenchmarkResult getBenchmarkResult(const std::string& name) const;
    
private:
    void recordBenchmarkResult(const BenchmarkResult& result);
    std::chrono::microseconds measureExecutionTime(const std::function<void()>& func);
    double measureMemoryUsage();
    void warmupSystem();
    void cleanupAfterBenchmark();
};

// Load testing framework
class LoadTestFramework {
private:
    struct LoadTestConfig {
        size_t concurrent_users;
        std::chrono::seconds duration;
        std::chrono::milliseconds ramp_up_time;
        std::chrono::milliseconds think_time;
        double error_threshold;
    };
    
    struct LoadTestResult {
        std::string test_name;
        LoadTestConfig config;
        std::chrono::microseconds total_duration;
        size_t total_requests;
        size_t successful_requests;
        size_t failed_requests;
        double average_response_time_ms;
        double min_response_time_ms;
        double max_response_time_ms;
        double requests_per_second;
        double error_rate;
        std::vector<double> response_time_percentiles;
    };
    
    std::vector<LoadTestResult> load_test_results;
    mutable std::mutex results_mtx;
    
public:
    LoadTestFramework();
    
    // Load test execution
    LoadTestResult runLoadTest(const std::string& test_name,
                              const LoadTestConfig& config,
                              const std::function<HttpResponse(const HttpRequest&)>& operation);
    
    // Predefined load tests
    LoadTestResult testVoterRegistrationLoad();
    LoadTestResult testVoterLookupLoad();
    LoadTestResult testVoterUpdateLoad();
    LoadTestResult testBatchOperationsLoad();
    LoadTestResult testAnalyticsLoad();
    LoadTestResult testMLPredictionsLoad();
    
    // Stress testing
    LoadTestResult runStressTest(const std::string& test_name,
                                const std::function<HttpResponse(const HttpRequest&)>& operation);
    
    // Results and reporting
    const std::vector<LoadTestResult>& getResults() const;
    void generateLoadTestReport(std::ostream& os) const;
    void exportLoadTestResults(const std::string& filename) const;
    
    // Analysis
    std::vector<LoadTestResult> getTestsAboveThreshold(double error_threshold) const;
    std::vector<LoadTestResult> getSlowTests(double max_response_time_ms) const;
    LoadTestResult getBestPerformingTest() const;
    
private:
    void recordLoadTestResult(const LoadTestResult& result);
    std::vector<double> calculatePercentiles(const std::vector<double>& values) const;
    void simulateUserLoad(const LoadTestConfig& config,
                         const std::function<HttpResponse(const HttpRequest&)>& operation,
                         std::atomic<size_t>& request_count,
                         std::atomic<size_t>& success_count,
                         std::atomic<size_t>& failure_count,
                         std::vector<double>& response_times);
};

// Integration test suite
class IntegrationTestSuite : public TestSuite {
private:
    std::unique_ptr<VoterRegistry> voter_registry;
    std::unique_ptr<AnalyticsEngine> analytics_engine;
    std::unique_ptr<SecurityManager> security_manager;
    std::unique_ptr<MLPredictor> ml_predictor;
    std::unique_ptr<DistributedVoterRegistry> distributed_registry;
    std::unique_ptr<ApiServerCoordinator> api_server;
    
public:
    IntegrationTestSuite();
    ~IntegrationTestSuite();
    
    void runAllTests() override;
    void runTest(const std::string& test_name) override;
    std::vector<std::string> getTestNames() const override;
    void addTest(const std::string& name, const std::function<void()>& test_func) override;
    
private:
    void testEndToEndVoterFlow();
    void testAnalyticsIntegration();
    void testSecurityIntegration();
    void testMLIntegration();
    void testDistributedSystemIntegration();
    void testApiIntegration();
    void testPerformanceIntegration();
    void testFailoverIntegration();
    void testDataConsistencyIntegration();
    void testMonitoringIntegration();
    
    void setupIntegrationEnvironment();
    void cleanupIntegrationEnvironment();
    void waitForSystemStabilization();
};

// Test data generator
class TestDataGenerator {
private:
    std::mt19937 rng;
    std::vector<std::string> first_names;
    std::vector<std::string> last_names;
    std::vector<std::string> addresses;
    std::vector<std::string> emails;
    std::vector<std::string> phone_numbers;
    
public:
    TestDataGenerator();
    
    // Voter data generation
    std::string generateVoterId();
    std::string generateName();
    std::string generateAddress();
    std::string generateEmail();
    std::string generatePhoneNumber();
    int generateAge();
    char generateGender();
    
    // Batch generation
    std::vector<Voter> generateVoters(size_t count);
    std::vector<std::string> generateVoterIds(size_t count);
    
    // Realistic data generation
    Voter generateRealisticVoter();
    std::vector<Voter> generateRealisticVoters(size_t count);
    
    // Performance test data
    std::vector<Voter> generatePerformanceTestData(size_t count);
    std::vector<std::string> generateLookupIds(size_t count);
    
    // Configuration
    void setSeed(unsigned int seed);
    void loadRealisticData(const std::string& data_file);
    
private:
    void initializeDefaultData();
    std::string generateRandomString(size_t length);
    std::string generateRandomNumber(size_t length);
};

// Comprehensive testing coordinator
class TestingCoordinator {
private:
    std::unique_ptr<VoterRegistryTestSuite> unit_tests;
    std::unique_ptr<PerformanceBenchmarkSuite> benchmarks;
    std::unique_ptr<LoadTestFramework> load_tests;
    std::unique_ptr<IntegrationTestSuite> integration_tests;
    std::unique_ptr<TestDataGenerator> data_generator;
    
    // Test configuration
    bool run_unit_tests;
    bool run_benchmarks;
    bool run_load_tests;
    bool run_integration_tests;
    std::string output_directory;
    
    // Test results aggregation
    std::map<std::string, std::vector<TestResult>> all_test_results;
    std::map<std::string, std::vector<BenchmarkResult>> all_benchmark_results;
    std::map<std::string, std::vector<LoadTestResult>> all_load_test_results;
    
public:
    TestingCoordinator();
    ~TestingCoordinator();
    
    // Test execution
    void runAllTests();
    void runUnitTests();
    void runBenchmarks();
    void runLoadTests();
    void runIntegrationTests();
    
    // Configuration
    void setTestConfiguration(bool unit, bool benchmark, bool load, bool integration);
    void setOutputDirectory(const std::string& directory);
    
    // Reporting
    void generateComprehensiveReport(std::ostream& os) const;
    void exportAllResults(const std::string& base_filename) const;
    void generateTestSummary(std::ostream& os) const;
    
    // Analysis
    double getOverallPassRate() const;
    std::chrono::microseconds getTotalTestTime() const;
    std::vector<std::string> getFailedTests() const;
    std::vector<std::string> getSlowTests() const;
    
    // Integration
    VoterRegistryTestSuite& getUnitTests();
    PerformanceBenchmarkSuite& getBenchmarks();
    LoadTestFramework& getLoadTests();
    IntegrationTestSuite& getIntegrationTests();
    TestDataGenerator& getDataGenerator();
    
private:
    void aggregateResults();
    void createOutputDirectory();
    std::string formatDuration(std::chrono::microseconds duration) const;
    std::string formatPercentage(double percentage) const;
};

} // namespace hft_voter
