#include "include/analytics_engine.h"
#include <algorithm>
#include <shared_mutex>
#include <numeric>
#include <cmath>

namespace hft_voter {

// SlidingWindow template implementations moved to header file (required for templates)

// MetricsCollector implementation
void MetricsCollector::incrementCounter(const std::string& name, uint64_t value) {
    counters[name].fetch_add(value);
}

void MetricsCollector::setGauge(const std::string& name, double value) {
    gauges[name].add(value);
}

void MetricsCollector::recordHistogram(const std::string& name, double value) {
    std::lock_guard<std::shared_timed_mutex> lock(mtx);
    histograms[name].push_back(value);
    
    // Keep only recent values
    if (histograms[name].size() > 10000) {
        histograms[name].erase(histograms[name].begin(), 
                             histograms[name].begin() + 1000);
    }
}

uint64_t MetricsCollector::getCounter(const std::string& name) const {
    auto it = counters.find(name);
    return (it != counters.end()) ? it->second.load() : 0;
}

double MetricsCollector::getGaugeAverage(const std::string& name) const {
    auto it = gauges.find(name);
    return (it != gauges.end()) ? it->second.getAverage() : 0.0;
}

std::vector<double> MetricsCollector::getHistogram(const std::string& name) const {
    std::shared_lock<std::shared_timed_mutex> lock(mtx);
    auto it = histograms.find(name);
    return (it != histograms.end()) ? it->second : std::vector<double>{};
}

std::map<std::string, uint64_t> MetricsCollector::getAllCounters() const {
    std::map<std::string, uint64_t> result;
    for (const auto& [name, counter] : counters) {
        result[name] = counter.load();
    }
    return result;
}

std::map<std::string, double> MetricsCollector::getAllGaugeAverages() const {
    std::map<std::string, double> result;
    for (const auto& [name, gauge] : gauges) {
        result[name] = gauge.getAverage();
    }
    return result;
}

void MetricsCollector::clearMetric(const std::string& name) {
    counters.erase(name);
    gauges.erase(name);
    
    std::lock_guard<std::shared_timed_mutex> lock(mtx);
    histograms.erase(name);
}

void MetricsCollector::clearAllMetrics() {
    counters.clear();
    gauges.clear();
    
    std::lock_guard<std::shared_timed_mutex> lock(mtx);
    histograms.clear();
}

std::vector<std::string> MetricsCollector::getMetricNames() const {
    std::vector<std::string> names;
    
    for (const auto& [name, _] : counters) {
        names.push_back(name);
    }
    
    for (const auto& [name, _] : gauges) {
        if (std::find(names.begin(), names.end(), name) == names.end()) {
            names.push_back(name);
        }
    }
    
    std::shared_lock<std::shared_timed_mutex> lock(mtx);
    for (const auto& [name, _] : histograms) {
        if (std::find(names.begin(), names.end(), name) == names.end()) {
            names.push_back(name);
        }
    }
    
    return names;
}

// AnomalyDetector implementation
bool AnomalyDetector::detectAnomaly(const std::string& metric_name, double value) {
    double z_score = calculateZScore(metric_name, value);
    
    if (std::abs(z_score) > ANOMALY_THRESHOLD) {
        std::lock_guard<std::mutex> lock(mtx);
        
        AnomalyPoint anomaly;
        anomaly.timestamp = std::chrono::system_clock::now();
        anomaly.metric_name = metric_name;
        anomaly.value = value;
        anomaly.z_score = z_score;
        anomaly.severity = std::abs(z_score) / ANOMALY_THRESHOLD;
        
        anomalies.push_back(anomaly);
        
        // Keep only recent anomalies
        if (anomalies.size() > 1000) {
            anomalies.erase(anomalies.begin(), anomalies.begin() + 100);
        }
        
        return true;
    }
    
    return false;
}

std::vector<AnomalyDetector::AnomalyPoint> AnomalyDetector::getRecentAnomalies(size_t count) const {
    std::lock_guard<std::mutex> lock(mtx);
    
    size_t start_index = (anomalies.size() > count) ? anomalies.size() - count : 0;
    return std::vector<AnomalyPoint>(anomalies.begin() + start_index, anomalies.end());
}

void AnomalyDetector::clearAnomalies() {
    std::lock_guard<std::mutex> lock(mtx);
    anomalies.clear();
}

double AnomalyDetector::calculateZScore(const std::string& metric_name, double value) const {
    auto it = baseline_windows.find(metric_name);
    if (it == baseline_windows.end()) {
        return 0.0; // No baseline data
    }
    
    const auto& window = it->second;
    double mean = window.getAverage();
    double std_dev = window.getStandardDeviation();
    
    if (std_dev == 0.0) {
        return 0.0;
    }
    
    return (value - mean) / std_dev;
}

// AnalyticsEngine implementation
AnalyticsEngine::AnalyticsEngine() {
    processing_thread = std::thread(&AnalyticsEngine::processingLoop, this);
}

AnalyticsEngine::~AnalyticsEngine() {
    should_stop.store(true);
    cv.notify_all();
    if (processing_thread.joinable()) {
        processing_thread.join();
    }
}

void AnalyticsEngine::recordRegistration(const std::string& voter_id, const std::chrono::microseconds& latency) {
    metrics.incrementCounter("registrations_total", 1);
    metrics.setGauge("registration_latency_ms", latency.count() / 1000.0);
    registration_rate.add(latency.count() / 1000.0);
    
    // Add to task queue for background processing
    {
        std::lock_guard<std::mutex> lock(queue_mutex);
        task_queue.push([this, voter_id, latency]() {
            updateTimeSeries("registration_rate", 1.0);
            updateTimeSeries("registration_latency", latency.count() / 1000.0);
        });
    }
    cv.notify_one();
}

void AnalyticsEngine::recordLookup(const std::string& voter_id, const std::chrono::microseconds& latency, bool found) {
    metrics.incrementCounter("lookups_total", 1);
    if (found) {
        metrics.incrementCounter("lookups_successful", 1);
    } else {
        metrics.incrementCounter("lookups_failed", 1);
    }
    
    metrics.setGauge("lookup_latency_ms", latency.count() / 1000.0);
    lookup_latency.add(latency.count() / 1000.0);
}

void AnalyticsEngine::recordError(const std::string& operation, const std::string& error_type) {
    metrics.incrementCounter("errors_total", 1);
    metrics.incrementCounter("errors_" + error_type, 1);
    error_rate.add(1.0);
}

void AnalyticsEngine::recordSuspiciousActivity(const std::string& voter_id, const std::string& activity_type) {
    metrics.incrementCounter("suspicious_activities_total", 1);
    metrics.incrementCounter("suspicious_" + activity_type, 1);
}

double AnalyticsEngine::getCurrentRegistrationRate() const {
    return registration_rate.getAverage() * 1000.0; // Convert to per second
}

double AnalyticsEngine::getAverageLookupLatency() const {
    return lookup_latency.getAverage();
}

double AnalyticsEngine::getCurrentErrorRate() const {
    return error_rate.getAverage() * 100.0; // Convert to percentage
}

std::vector<std::string> AnalyticsEngine::getTopSuspiciousVoters(size_t count) const {
    // This would be implemented with actual suspicious voter tracking
    return std::vector<std::string>(count, "SUSPICIOUS_VOTER");
}

std::vector<double> AnalyticsEngine::getRegistrationTrend(size_t window_minutes) const {
    std::shared_lock<std::shared_timed_mutex> lock(ts_mtx);
    auto it = time_series.find("registration_rate");
    if (it == time_series.end()) {
        return {};
    }
    
    const auto& data = it->second;
    size_t window_size = window_minutes * 60; // Convert to seconds
    size_t start_index = (data.size() > window_size) ? data.size() - window_size : 0;
    
    return std::vector<double>(data.begin() + start_index, data.end());
}

std::vector<double> AnalyticsEngine::getLatencyTrend(size_t window_minutes) const {
    std::shared_lock<std::shared_timed_mutex> lock(ts_mtx);
    auto it = time_series.find("registration_latency");
    if (it == time_series.end()) {
        return {};
    }
    
    const auto& data = it->second;
    size_t window_size = window_minutes * 60;
    size_t start_index = (data.size() > window_size) ? data.size() - window_size : 0;
    
    return std::vector<double>(data.begin() + start_index, data.end());
}

std::vector<double> AnalyticsEngine::getErrorTrend(size_t window_minutes) const {
    std::shared_lock<std::shared_timed_mutex> lock(ts_mtx);
    auto it = time_series.find("error_rate");
    if (it == time_series.end()) {
        return {};
    }
    
    const auto& data = it->second;
    size_t window_size = window_minutes * 60;
    size_t start_index = (data.size() > window_size) ? data.size() - window_size : 0;
    
    return std::vector<double>(data.begin() + start_index, data.end());
}

double AnalyticsEngine::predictRegistrationRate(size_t minutes_ahead) const {
    auto trend = getRegistrationTrend(60); // Last hour
    if (trend.empty()) {
        return 0.0;
    }
    
    // Simple linear regression for prediction
    double trend_slope = calculateTrend(trend);
    return trend.back() + trend_slope * minutes_ahead;
}

double AnalyticsEngine::predictSystemLoad(size_t minutes_ahead) const {
    auto latency_trend = getLatencyTrend(30); // Last 30 minutes
    if (latency_trend.empty()) {
        return 0.0;
    }
    
    double trend_slope = calculateTrend(latency_trend);
    return latency_trend.back() + trend_slope * minutes_ahead;
}

std::vector<std::string> AnalyticsEngine::predictSuspiciousVoters(size_t count) const {
    // This would use ML models for prediction
    return std::vector<std::string>(count, "PREDICTED_SUSPICIOUS");
}

void AnalyticsEngine::generateReport(std::ostream& os) const {
    os << "=== Analytics Engine Report ===\n";
    os << "Registration Rate: " << getCurrentRegistrationRate() << " reg/sec\n";
    os << "Average Lookup Latency: " << getAverageLookupLatency() << " ms\n";
    os << "Current Error Rate: " << getCurrentErrorRate() << "%\n";
    os << "Suspicious Activities: " << metrics.getCounter("suspicious_activities_total") << "\n";
    
    os << "\n=== Metrics Summary ===\n";
    auto counters = metrics.getAllCounters();
    for (const auto& [name, value] : counters) {
        os << name << ": " << value << "\n";
    }
}

std::string AnalyticsEngine::getHealthStatus() const {
    double error_rate = getCurrentErrorRate();
    double latency = getAverageLookupLatency();
    
    if (error_rate > 5.0 || latency > 100.0) {
        return "CRITICAL";
    } else if (error_rate > 2.0 || latency > 50.0) {
        return "WARNING";
    } else {
        return "HEALTHY";
    }
}

MetricsCollector& AnalyticsEngine::getMetricsCollector() {
    return metrics;
}

AnomalyDetector& AnalyticsEngine::getAnomalyDetector() {
    return anomaly_detector;
}

void AnalyticsEngine::processingLoop() {
    while (!should_stop.load()) {
        std::unique_lock<std::mutex> lock(queue_mutex);
        cv.wait_for(lock, std::chrono::milliseconds(100), [this] { return should_stop.load(); });
        
        processTaskQueue();
    }
}

void AnalyticsEngine::processTaskQueue() {
    std::function<void()> task;
    while (true) {
        {
            std::lock_guard<std::mutex> lock(queue_mutex);
            if (task_queue.empty()) {
                break;
            }
            task = task_queue.front();
            task_queue.pop();
        }
        
        try {
            task();
        } catch (const std::exception& e) {
            // Log error but continue processing
        }
    }
}

void AnalyticsEngine::updateTimeSeries(const std::string& metric_name, double value) {
    std::unique_lock<std::shared_timed_mutex> lock(ts_mtx);
    time_series[metric_name].push_back(value);
    
    // Keep only recent data (last 24 hours at 1-second resolution)
    if (time_series[metric_name].size() > 86400) {
        time_series[metric_name].erase(time_series[metric_name].begin(), 
                                      time_series[metric_name].begin() + 3600);
    }
}

double AnalyticsEngine::calculateTrend(const std::vector<double>& data) const {
    if (data.size() < 2) {
        return 0.0;
    }
    
    // Simple linear trend calculation
    double sum_x = 0, sum_y = 0, sum_xy = 0, sum_x2 = 0;
    size_t n = data.size();
    
    for (size_t i = 0; i < n; ++i) {
        double x = static_cast<double>(i);
        double y = data[i];
        
        sum_x += x;
        sum_y += y;
        sum_xy += x * y;
        sum_x2 += x * x;
    }
    
    return (n * sum_xy - sum_x * sum_y) / (n * sum_x2 - sum_x * sum_x);
}

std::vector<double> AnalyticsEngine::exponentialSmoothing(const std::vector<double>& data, double alpha) const {
    if (data.empty()) {
        return {};
    }
    
    std::vector<double> smoothed;
    smoothed.reserve(data.size());
    
    smoothed.push_back(data[0]);
    for (size_t i = 1; i < data.size(); ++i) {
        double smoothed_value = alpha * data[i] + (1 - alpha) * smoothed.back();
        smoothed.push_back(smoothed_value);
    }
    
    return smoothed;
}

} // namespace hft_voter
