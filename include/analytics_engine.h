#pragma once

#include <vector>
#include <array>
#include <map>
#include <chrono>
#include <atomic>
#include <mutex>
#include <shared_mutex>
#include <thread>
#include <queue>
#include <algorithm>
#include <numeric>
#include <cmath>

namespace hft_voter {

// Sliding window for real-time analytics
template<typename T, size_t WindowSize>
class SlidingWindow {
private:
    std::array<T, WindowSize> data;
    std::atomic<size_t> current_index{0};
    std::atomic<size_t> count{0};
    
public:
    void add(const T& value) {
        data[current_index.load()] = value;
        current_index.store((current_index.load() + 1) % WindowSize);
        count.fetch_add(1);
    }
    
    T getAverage() const {
        if (count.load() == 0) return T{};
        size_t current_count = std::min(count.load(), WindowSize);
        T sum = T{};
        for (size_t i = 0; i < current_count; ++i) {
            sum += data[i];
        }
        return sum / static_cast<T>(current_count);
    }
    
    T getMedian() const {
        if (count.load() == 0) return T{};
        size_t current_count = std::min(count.load(), WindowSize);
        std::vector<T> sorted_data(data.begin(), data.begin() + current_count);
        std::sort(sorted_data.begin(), sorted_data.end());
        if (current_count % 2 == 0) {
            return (sorted_data[current_count / 2 - 1] + sorted_data[current_count / 2]) / 2;
        } else {
            return sorted_data[current_count / 2];
        }
    }
    
    T getMin() const {
        if (count.load() == 0) return T{};
        size_t current_count = std::min(count.load(), WindowSize);
        return *std::min_element(data.begin(), data.begin() + current_count);
    }
    
    T getMax() const {
        if (count.load() == 0) return T{};
        size_t current_count = std::min(count.load(), WindowSize);
        return *std::max_element(data.begin(), data.begin() + current_count);
    }
    
    T getStandardDeviation() const {
        if (count.load() == 0) return T{};
        T mean = getAverage();
        size_t current_count = std::min(count.load(), WindowSize);
        T sum_squared_diff = T{};
        for (size_t i = 0; i < current_count; ++i) {
            T diff = data[i] - mean;
            sum_squared_diff += diff * diff;
        }
        return std::sqrt(sum_squared_diff / static_cast<T>(current_count));
    }
    
    std::vector<T> getPercentiles(const std::vector<double>& percentiles) const {
        if (count.load() == 0) return {};
        size_t current_count = std::min(count.load(), WindowSize);
        std::vector<T> sorted_data(data.begin(), data.begin() + current_count);
        std::sort(sorted_data.begin(), sorted_data.end());
        std::vector<T> results;
        for (double p : percentiles) {
            size_t index = static_cast<size_t>(p * (current_count - 1));
            results.push_back(sorted_data[index]);
        }
        return results;
    }
    
    void clear() {
        current_index.store(0);
        count.store(0);
        std::fill(data.begin(), data.end(), T{});
    }
    
    size_t size() const {
        return std::min(count.load(), WindowSize);
    }
};

// Real-time metrics collector
class MetricsCollector {
private:
    std::map<std::string, std::atomic<uint64_t>> counters;
    std::map<std::string, SlidingWindow<double, 1000>> gauges;
    std::map<std::string, std::vector<double>> histograms;
    mutable std::shared_timed_mutex mtx;
    
public:
    void incrementCounter(const std::string& name, uint64_t value = 1);
    void setGauge(const std::string& name, double value);
    void recordHistogram(const std::string& name, double value);
    
    uint64_t getCounter(const std::string& name) const;
    double getGaugeAverage(const std::string& name) const;
    std::vector<double> getHistogram(const std::string& name) const;
    
    std::map<std::string, uint64_t> getAllCounters() const;
    std::map<std::string, double> getAllGaugeAverages() const;
    
    // Management
    void clearMetric(const std::string& name);
    void clearAllMetrics();
    std::vector<std::string> getMetricNames() const;
};

// Anomaly detection using statistical methods
class AnomalyDetector {
private:
    struct AnomalyPoint {
        std::chrono::system_clock::time_point timestamp;
        std::string metric_name;
        double value;
        double z_score;
        double severity;
    };
    
    std::vector<AnomalyPoint> anomalies;
    std::map<std::string, SlidingWindow<double, 1000>> baseline_windows;
    mutable std::mutex mtx;
    
    static constexpr double ANOMALY_THRESHOLD = 3.0; // Z-score threshold
    
public:
    bool detectAnomaly(const std::string& metric_name, double value);
    std::vector<AnomalyPoint> getRecentAnomalies(size_t count = 100) const;
    void clearAnomalies();
    double calculateZScore(const std::string& metric_name, double value) const;
};

// Real-time analytics engine
class AnalyticsEngine {
private:
    MetricsCollector metrics;
    AnomalyDetector anomaly_detector;
    
    // Real-time processing
    std::thread processing_thread;
    std::atomic<bool> should_stop{false};
    std::queue<std::function<void()>> task_queue;
    std::mutex queue_mutex;
    std::condition_variable cv;
    
    // Analytics windows
    SlidingWindow<double, 1000> registration_rate;
    SlidingWindow<double, 1000> lookup_latency;
    SlidingWindow<double, 1000> error_rate;
    
    // Trend analysis
    std::map<std::string, std::vector<double>> time_series;
    mutable std::shared_timed_mutex ts_mtx;
    
public:
    AnalyticsEngine();
    ~AnalyticsEngine();
    
    // Event recording
    void recordRegistration(const std::string& voter_id, const std::chrono::microseconds& latency);
    void recordLookup(const std::string& voter_id, const std::chrono::microseconds& latency, bool found);
    void recordError(const std::string& operation, const std::string& error_type);
    void recordSuspiciousActivity(const std::string& voter_id, const std::string& activity_type);
    
    // Real-time analytics
    double getCurrentRegistrationRate() const; // registrations per second
    double getAverageLookupLatency() const;
    double getCurrentErrorRate() const;
    std::vector<std::string> getTopSuspiciousVoters(size_t count = 10) const;
    
    // Trend analysis
    std::vector<double> getRegistrationTrend(size_t window_minutes = 60) const;
    std::vector<double> getLatencyTrend(size_t window_minutes = 60) const;
    std::vector<double> getErrorTrend(size_t window_minutes = 60) const;
    
    // Predictive analytics
    double predictRegistrationRate(size_t minutes_ahead = 5) const;
    double predictSystemLoad(size_t minutes_ahead = 5) const;
    std::vector<std::string> predictSuspiciousVoters(size_t count = 5) const;
    
    // Reporting
    void generateReport(std::ostream& os) const;
    std::string getHealthStatus() const;
    
    // Integration
    MetricsCollector& getMetricsCollector();
    AnomalyDetector& getAnomalyDetector();
    
private:
    void processingLoop();
    void processTaskQueue();
    void updateTimeSeries(const std::string& metric_name, double value);
    double calculateTrend(const std::vector<double>& data) const;
    std::vector<double> exponentialSmoothing(const std::vector<double>& data, double alpha = 0.3) const;
};

} // namespace hft_voter
