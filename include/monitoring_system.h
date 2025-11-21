#pragma once

#include <string>
#include <vector>
#include <map>
#include <chrono>
#include <atomic>
#include <mutex>
#include <thread>
#include <queue>
#include <condition_variable>
#include <functional>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <memory>

namespace hft_voter {

// System metrics collector
class SystemMetrics {
private:
    struct CPUInfo {
        std::atomic<double> usage_percent{0.0};
        std::atomic<uint64_t> user_time{0};
        std::atomic<uint64_t> system_time{0};
        std::atomic<uint64_t> idle_time{0};
        std::chrono::system_clock::time_point last_update;
    };
    
    struct MemoryInfo {
        std::atomic<uint64_t> total_memory{0};
        std::atomic<uint64_t> used_memory{0};
        std::atomic<uint64_t> free_memory{0};
        std::atomic<uint64_t> cached_memory{0};
        std::atomic<uint64_t> buffer_memory{0};
    };
    
    struct DiskInfo {
        std::atomic<uint64_t> total_space{0};
        std::atomic<uint64_t> used_space{0};
        std::atomic<uint64_t> free_space{0};
        std::atomic<uint64_t> read_bytes{0};
        std::atomic<uint64_t> write_bytes{0};
        std::atomic<uint64_t> read_ops{0};
        std::atomic<uint64_t> write_ops{0};
    };
    
    struct NetworkInfo {
        std::atomic<uint64_t> bytes_received{0};
        std::atomic<uint64_t> bytes_sent{0};
        std::atomic<uint64_t> packets_received{0};
        std::atomic<uint64_t> packets_sent{0};
        std::atomic<uint64_t> errors_received{0};
        std::atomic<uint64_t> errors_sent{0};
    };
    
    CPUInfo cpu_info;
    MemoryInfo memory_info;
    DiskInfo disk_info;
    NetworkInfo network_info;
    
    std::thread metrics_thread;
    std::atomic<bool> should_stop{false};
    std::chrono::milliseconds update_interval{1000};
    
public:
    SystemMetrics();
    ~SystemMetrics();
    
    void start();
    void stop();
    void setUpdateInterval(std::chrono::milliseconds interval);
    
    // CPU metrics
    double getCPUUsage() const;
    uint64_t getUserTime() const;
    uint64_t getSystemTime() const;
    uint64_t getIdleTime() const;
    
    // Memory metrics
    uint64_t getTotalMemory() const;
    uint64_t getUsedMemory() const;
    uint64_t getFreeMemory() const;
    double getMemoryUsagePercent() const;
    
    // Disk metrics
    uint64_t getTotalDiskSpace() const;
    uint64_t getUsedDiskSpace() const;
    uint64_t getFreeDiskSpace() const;
    double getDiskUsagePercent() const;
    uint64_t getDiskReadBytes() const;
    uint64_t getDiskWriteBytes() const;
    
    // Network metrics
    uint64_t getNetworkBytesReceived() const;
    uint64_t getNetworkBytesSent() const;
    uint64_t getNetworkPacketsReceived() const;
    uint64_t getNetworkPacketsSent() const;
    
    // Comprehensive metrics
    std::map<std::string, double> getAllMetrics() const;
    
private:
    void metricsLoop();
    void updateCPUMetrics();
    void updateMemoryMetrics();
    void updateDiskMetrics();
    void updateNetworkMetrics();
    void readProcStat();
    void readProcMeminfo();
    void readProcDiskstats();
    void readProcNetdev();
};

// Application metrics collector
class ApplicationMetrics {
private:
    struct MetricValue {
        std::atomic<double> value{0.0};
        std::atomic<uint64_t> count{0};
        std::chrono::system_clock::time_point last_update;
        std::vector<double> history;
    };
    
    std::map<std::string, MetricValue> metrics;
    mutable std::shared_mutex metrics_mtx;
    
    static constexpr size_t HISTORY_SIZE = 1000;
    
public:
    // Counter metrics
    void incrementCounter(const std::string& name, double value = 1.0);
    void decrementCounter(const std::string& name, double value = 1.0);
    void setCounter(const std::string& name, double value);
    
    // Gauge metrics
    void setGauge(const std::string& name, double value);
    void updateGauge(const std::string& name, double delta);
    
    // Timer metrics
    void recordTiming(const std::string& name, std::chrono::microseconds duration);
    void recordTiming(const std::string& name, double milliseconds);
    
    // Histogram metrics
    void recordHistogram(const std::string& name, double value);
    
    // Metric retrieval
    double getCounterValue(const std::string& name) const;
    double getGaugeValue(const std::string& name) const;
    double getAverageTiming(const std::string& name) const;
    std::vector<double> getHistogram(const std::string& name) const;
    
    // Statistics
    double getMetricAverage(const std::string& name) const;
    double getMetricMin(const std::string& name) const;
    double getMetricMax(const std::string& name) const;
    double getMetricStandardDeviation(const std::string& name) const;
    
    // History and trends
    std::vector<double> getMetricHistory(const std::string& name) const;
    double getMetricTrend(const std::string& name) const;
    
    // Bulk operations
    std::map<std::string, double> getAllCounters() const;
    std::map<std::string, double> getAllGauges() const;
    std::map<std::string, double> getAllTimings() const;
    
    // Management
    void clearMetric(const std::string& name);
    void clearAllMetrics();
    std::vector<std::string> getMetricNames() const;
    
private:
    void updateMetricHistory(const std::string& name, double value);
    MetricValue& getOrCreateMetric(const std::string& name);
    const MetricValue& getMetric(const std::string& name) const;
};

// Health check system
class HealthChecker {
public:
    enum class HealthStatus {
        HEALTHY,
        WARNING,
        CRITICAL,
        UNKNOWN
    };
    
    struct HealthCheck {
        std::string name;
        std::function<HealthStatus()> check_function;
        std::chrono::milliseconds timeout;
        std::chrono::milliseconds interval;
        std::chrono::system_clock::time_point last_check;
        HealthStatus last_status;
        std::string last_message;
    };
    
private:
    std::map<std::string, HealthCheck> health_checks;
    mutable std::shared_mutex checks_mtx;
    
    std::thread health_thread;
    std::atomic<bool> should_stop{false};
    
public:
    HealthChecker();
    ~HealthChecker();
    
    void start();
    void stop();
    
    // Health check management
    void addHealthCheck(const std::string& name, 
                       const std::function<HealthStatus()>& check_function,
                       std::chrono::milliseconds interval = std::chrono::seconds(30),
                       std::chrono::milliseconds timeout = std::chrono::seconds(5));
    void removeHealthCheck(const std::string& name);
    
    // Health status
    HealthStatus getOverallHealth() const;
    HealthStatus getHealthCheckStatus(const std::string& name) const;
    std::map<std::string, HealthStatus> getAllHealthStatuses() const;
    
    // Health check results
    std::string getHealthCheckMessage(const std::string& name) const;
    std::chrono::system_clock::time_point getLastCheckTime(const std::string& name) const;
    
    // Reporting
    std::string generateHealthReport() const;
    void exportHealthReport(const std::string& filename) const;
    
private:
    void healthCheckLoop();
    void runHealthCheck(HealthCheck& check);
    HealthStatus executeHealthCheck(const HealthCheck& check);
};

// Alert system
class AlertManager {
public:
    enum class AlertLevel {
        INFO,
        WARNING,
        ERROR,
        CRITICAL
    };
    
    struct Alert {
        std::string id;
        std::string title;
        std::string message;
        AlertLevel level;
        std::chrono::system_clock::time_point timestamp;
        std::map<std::string, std::string> metadata;
        bool acknowledged;
        std::string acknowledged_by;
        std::chrono::system_clock::time_point acknowledged_at;
    };
    
private:
    std::vector<Alert> active_alerts;
    std::vector<Alert> alert_history;
    mutable std::mutex alerts_mtx;
    
    // Alert handlers
    std::vector<std::function<void(const Alert&)>> alert_handlers;
    mutable std::mutex handlers_mtx;
    
    // Alert rules
    struct AlertRule {
        std::string metric_name;
        std::function<bool(double)> condition;
        AlertLevel level;
        std::string message_template;
        std::chrono::milliseconds cooldown;
        std::chrono::system_clock::time_point last_triggered;
    };
    
    std::vector<AlertRule> alert_rules;
    mutable std::mutex rules_mtx;
    
public:
    AlertManager();
    
    // Alert management
    void raiseAlert(const std::string& title, const std::string& message, 
                   AlertLevel level, const std::map<std::string, std::string>& metadata = {});
    void acknowledgeAlert(const std::string& alert_id, const std::string& acknowledged_by);
    void resolveAlert(const std::string& alert_id);
    
    // Alert handlers
    void addAlertHandler(const std::function<void(const Alert&)>& handler);
    void removeAllAlertHandlers();
    
    // Alert rules
    void addAlertRule(const std::string& metric_name,
                     const std::function<bool(double)>& condition,
                     AlertLevel level,
                     const std::string& message_template,
                     std::chrono::milliseconds cooldown = std::chrono::minutes(5));
    void removeAlertRule(const std::string& metric_name);
    void evaluateAlertRules(const std::string& metric_name, double value);
    
    // Alert queries
    std::vector<Alert> getActiveAlerts() const;
    std::vector<Alert> getAlertHistory(size_t count = 100) const;
    std::vector<Alert> getAlertsByLevel(AlertLevel level) const;
    std::vector<Alert> getUnacknowledgedAlerts() const;
    
    // Alert statistics
    size_t getActiveAlertCount() const;
    size_t getAlertCountByLevel(AlertLevel level) const;
    double getAverageAlertResolutionTime() const;
    
    // Management
    void clearResolvedAlerts();
    void clearAlertHistory();
    
private:
    std::string generateAlertId();
    void notifyAlertHandlers(const Alert& alert);
    bool isAlertInCooldown(const AlertRule& rule) const;
};

// Comprehensive monitoring system
class MonitoringSystem {
private:
    std::unique_ptr<SystemMetrics> system_metrics;
    std::unique_ptr<ApplicationMetrics> app_metrics;
    std::unique_ptr<HealthChecker> health_checker;
    std::unique_ptr<AlertManager> alert_manager;
    
    // Monitoring configuration
    std::chrono::milliseconds metrics_update_interval{1000};
    std::chrono::milliseconds health_check_interval{30000};
    bool monitoring_enabled;
    
    // Data export
    std::thread export_thread;
    std::atomic<bool> should_stop_export{false};
    std::string export_directory;
    std::chrono::minutes export_interval{5};
    
public:
    MonitoringSystem();
    ~MonitoringSystem();
    
    // System management
    void start();
    void stop();
    void configure(const std::map<std::string, std::string>& config);
    
    // Metrics integration
    void recordVoterOperation(const std::string& operation, 
                             const std::chrono::microseconds& latency,
                             bool success);
    void recordSystemEvent(const std::string& event_type, 
                          const std::map<std::string, std::string>& metadata);
    
    // Health monitoring
    void addCustomHealthCheck(const std::string& name,
                             const std::function<HealthChecker::HealthStatus()>& check);
    HealthChecker::HealthStatus getSystemHealth() const;
    
    // Alerting
    void addAlertRule(const std::string& metric_name,
                     const std::function<bool(double)>& condition,
                     AlertManager::AlertLevel level,
                     const std::string& message);
    void raiseSystemAlert(const std::string& title, const std::string& message,
                         AlertManager::AlertLevel level);
    
    // Reporting
    void generateMonitoringReport(std::ostream& os) const;
    void exportMetricsToCSV(const std::string& filename) const;
    void exportHealthReport(const std::string& filename) const;
    
    // Dashboard data
    std::map<std::string, double> getDashboardMetrics() const;
    std::vector<AlertManager::Alert> getRecentAlerts(size_t count = 10) const;
    std::string getSystemStatus() const;
    
    // Integration
    SystemMetrics& getSystemMetrics();
    ApplicationMetrics& getApplicationMetrics();
    HealthChecker& getHealthChecker();
    AlertManager& getAlertManager();
    
    // Configuration
    void setMetricsUpdateInterval(std::chrono::milliseconds interval);
    void setHealthCheckInterval(std::chrono::milliseconds interval);
    void setExportDirectory(const std::string& directory);
    void setExportInterval(std::chrono::minutes interval);
    
private:
    void exportLoop();
    void setupDefaultHealthChecks();
    void setupDefaultAlertRules();
    void exportMetrics();
    void exportHealthData();
    std::string formatTimestamp(const std::chrono::system_clock::time_point& tp) const;
};

} // namespace hft_voter
