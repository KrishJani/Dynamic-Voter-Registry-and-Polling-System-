#pragma once

#include <string>
#include <vector>
#include <map>
#include <memory>
#include <chrono>
#include <atomic>
#include <mutex>
#include <thread>
#include <queue>
#include <condition_variable>
#include <functional>
#include <future>
#include <sstream>
#include <iostream>
#include <regex>

namespace hft_voter {

// HTTP request/response structures
struct HttpRequest {
    std::string method;
    std::string path;
    std::map<std::string, std::string> headers;
    std::map<std::string, std::string> query_params;
    std::string body;
    std::string client_ip;
    std::chrono::system_clock::time_point timestamp;
    
    HttpRequest() : timestamp(std::chrono::system_clock::now()) {}
};

struct HttpResponse {
    int status_code;
    std::map<std::string, std::string> headers;
    std::string body;
    std::chrono::microseconds processing_time;
    
    HttpResponse() : status_code(200), processing_time(0) {}
};

// JSON serialization utilities
class JsonSerializer {
public:
    static std::string serialize(const std::map<std::string, std::string>& data);
    static std::string serialize(const std::vector<std::string>& data);
    static std::string serialize(const std::map<std::string, double>& data);
    static std::string serialize(const std::vector<double>& data);
    
    static std::map<std::string, std::string> deserializeMap(const std::string& json);
    static std::vector<std::string> deserializeStringArray(const std::string& json);
    static std::map<std::string, double> deserializeDoubleMap(const std::string& json);
    static std::vector<double> deserializeDoubleArray(const std::string& json);
    
private:
    static std::string escapeString(const std::string& str);
    static std::string unescapeString(const std::string& str);
};

// Route handler function type
using RouteHandler = std::function<HttpResponse(const HttpRequest&)>;

// Middleware function type
using Middleware = std::function<bool(const HttpRequest&, HttpResponse&)>;

// REST API router
class ApiRouter {
private:
    struct Route {
        std::string method;
        std::regex path_pattern;
        RouteHandler handler;
        std::vector<Middleware> middlewares;
    };
    
    std::vector<Route> routes;
    mutable std::shared_mutex routes_mtx;
    
    // Default handlers
    RouteHandler not_found_handler;
    RouteHandler error_handler;
    
public:
    ApiRouter();
    
    // Route registration
    void addRoute(const std::string& method, const std::string& path_pattern, 
                 const RouteHandler& handler, const std::vector<Middleware>& middlewares = {});
    void addGet(const std::string& path, const RouteHandler& handler, 
                const std::vector<Middleware>& middlewares = {});
    void addPost(const std::string& path, const RouteHandler& handler, 
                 const std::vector<Middleware>& middlewares = {});
    void addPut(const std::string& path, const RouteHandler& handler, 
                const std::vector<Middleware>& middlewares = {});
    void addDelete(const std::string& path, const RouteHandler& handler, 
                   const std::vector<Middleware>& middlewares = {});
    
    // Route handling
    HttpResponse handleRequest(const HttpRequest& request) const;
    
    // Default handlers
    void setNotFoundHandler(const RouteHandler& handler);
    void setErrorHandler(const RouteHandler& handler);
    
    // Route management
    void removeRoute(const std::string& method, const std::string& path);
    void clearRoutes();
    std::vector<std::string> getRegisteredRoutes() const;
    
private:
    std::smatch matchPath(const std::string& path, const std::regex& pattern) const;
    HttpResponse executeMiddlewares(const Route& route, const HttpRequest& request) const;
};

// Authentication middleware
class AuthenticationMiddleware {
private:
    std::map<std::string, std::string> valid_tokens; // token -> username
    mutable std::shared_mutex tokens_mtx;
    
public:
    AuthenticationMiddleware();
    
    bool authenticate(const HttpRequest& request, HttpResponse& response);
    std::string generateToken(const std::string& username);
    bool validateToken(const std::string& token, std::string& username);
    void revokeToken(const std::string& token);
    void revokeAllUserTokens(const std::string& username);
    
    // Token management
    void addValidToken(const std::string& token, const std::string& username);
    void removeToken(const std::string& token);
    std::vector<std::string> getUserTokens(const std::string& username) const;
    
private:
    std::string generateSecureToken();
    bool isTokenExpired(const std::string& token) const;
};

// Rate limiting middleware
class RateLimitMiddleware {
private:
    struct RateLimitInfo {
        std::atomic<uint32_t> request_count{0};
        std::chrono::system_clock::time_point window_start;
        std::atomic<bool> blocked{false};
    };
    
    std::map<std::string, RateLimitInfo> client_limits;
    mutable std::shared_mutex limits_mtx;
    
    uint32_t max_requests_per_minute;
    std::chrono::minutes window_duration;
    
public:
    RateLimitMiddleware(uint32_t max_requests = 100, std::chrono::minutes window = std::chrono::minutes(1));
    
    bool checkRateLimit(const HttpRequest& request, HttpResponse& response);
    void setRateLimit(uint32_t max_requests, std::chrono::minutes window);
    void resetRateLimit(const std::string& client_ip);
    void resetAllRateLimits();
    
    // Statistics
    uint32_t getCurrentRequestCount(const std::string& client_ip) const;
    bool isClientBlocked(const std::string& client_ip) const;
    std::vector<std::string> getBlockedClients() const;
    
private:
    void cleanupExpiredWindows();
    bool isWindowExpired(const RateLimitInfo& info) const;
};

// Request logging middleware
class LoggingMiddleware {
private:
    std::ofstream log_file;
    mutable std::mutex log_mtx;
    
    bool log_requests;
    bool log_responses;
    bool log_headers;
    bool log_body;
    
public:
    LoggingMiddleware(const std::string& log_filename = "api_access.log");
    ~LoggingMiddleware();
    
    bool logRequest(const HttpRequest& request, HttpResponse& response);
    
    // Configuration
    void setLogRequests(bool enable);
    void setLogResponses(bool enable);
    void setLogHeaders(bool enable);
    void setLogBody(bool enable);
    
    // Log management
    void rotateLogFile();
    void setLogFile(const std::string& filename);
    
private:
    void writeLogEntry(const std::string& entry);
    std::string formatRequest(const HttpRequest& request) const;
    std::string formatResponse(const HttpResponse& response) const;
    std::string formatTimestamp(const std::chrono::system_clock::time_point& tp) const;
};

// Async request processor
class AsyncRequestProcessor {
private:
    struct RequestTask {
        HttpRequest request;
        std::promise<HttpResponse> promise;
        std::chrono::system_clock::time_point queued_at;
    };
    
    std::queue<RequestTask> request_queue;
    std::mutex queue_mtx;
    std::condition_variable cv;
    
    std::vector<std::thread> worker_threads;
    std::atomic<bool> should_stop{false};
    
    ApiRouter& router;
    
public:
    AsyncRequestProcessor(ApiRouter& router, size_t worker_count = 4);
    ~AsyncRequestProcessor();
    
    std::future<HttpResponse> processRequestAsync(const HttpRequest& request);
    void start();
    void stop();
    
    // Configuration
    void setWorkerCount(size_t count);
    size_t getWorkerCount() const;
    size_t getQueueSize() const;
    
private:
    void workerLoop();
    void processRequest(RequestTask& task);
};

// HTTP server
class HttpServer {
private:
    std::string host;
    uint16_t port;
    std::unique_ptr<ApiRouter> router;
    std::unique_ptr<AsyncRequestProcessor> processor;
    
    // Middleware
    std::unique_ptr<AuthenticationMiddleware> auth_middleware;
    std::unique_ptr<RateLimitMiddleware> rate_limit_middleware;
    std::unique_ptr<LoggingMiddleware> logging_middleware;
    
    // Server state
    std::atomic<bool> is_running{false};
    std::thread server_thread;
    
    // Statistics
    std::atomic<uint64_t> total_requests{0};
    std::atomic<uint64_t> successful_requests{0};
    std::atomic<uint64_t> failed_requests{0};
    std::atomic<uint64_t> bytes_sent{0};
    std::atomic<uint64_t> bytes_received{0};
    
public:
    HttpServer(const std::string& host = "0.0.0.0", uint16_t port = 8080);
    ~HttpServer();
    
    // Server management
    bool start();
    void stop();
    bool isServerRunning() const;
    
    // Configuration
    void setHost(const std::string& host);
    void setPort(uint16_t port);
    std::string getHost() const;
    uint16_t getPort() const;
    
    // Router access
    ApiRouter& getRouter();
    
    // Middleware management
    void enableAuthentication(bool enable = true);
    void enableRateLimiting(bool enable = true, uint32_t max_requests = 100);
    void enableLogging(bool enable = true, const std::string& log_file = "api_access.log");
    
    // Statistics
    uint64_t getTotalRequests() const;
    uint64_t getSuccessfulRequests() const;
    uint64_t getFailedRequests() const;
    double getSuccessRate() const;
    uint64_t getBytesSent() const;
    uint64_t getBytesReceived() const;
    
    // Health check
    std::string getServerStatus() const;
    
private:
    void serverLoop();
    void handleClientConnection(int client_socket);
    HttpRequest parseHttpRequest(const std::string& raw_request) const;
    std::string buildHttpResponse(const HttpResponse& response) const;
    void updateStatistics(const HttpRequest& request, const HttpResponse& response);
};

// REST API controller for voter operations
class VoterApiController {
private:
    // Dependencies (would be injected in real implementation)
    std::shared_ptr<VoterRegistry> voter_registry;
    std::shared_ptr<AnalyticsEngine> analytics_engine;
    std::shared_ptr<SecurityManager> security_manager;
    std::shared_ptr<MLPredictor> ml_predictor;
    
public:
    VoterApiController(std::shared_ptr<VoterRegistry> registry,
                      std::shared_ptr<AnalyticsEngine> analytics,
                      std::shared_ptr<SecurityManager> security,
                      std::shared_ptr<MLPredictor> ml);
    
    // Voter CRUD operations
    HttpResponse createVoter(const HttpRequest& request);
    HttpResponse getVoter(const HttpRequest& request);
    HttpResponse updateVoter(const HttpRequest& request);
    HttpResponse deleteVoter(const HttpRequest& request);
    HttpResponse listVoters(const HttpRequest& request);
    
    // Advanced operations
    HttpResponse searchVoters(const HttpRequest& request);
    HttpResponse getVoterAnalytics(const HttpRequest& request);
    HttpResponse predictVoterBehavior(const HttpRequest& request);
    HttpResponse detectFraud(const HttpRequest& request);
    
    // Batch operations
    HttpResponse batchCreateVoters(const HttpRequest& request);
    HttpResponse batchUpdateVoters(const HttpRequest& request);
    HttpResponse batchDeleteVoters(const HttpRequest& request);
    
    // System operations
    HttpResponse getSystemStatus(const HttpRequest& request);
    HttpResponse getPerformanceMetrics(const HttpRequest& request);
    HttpResponse getHealthCheck(const HttpRequest& request);
    
    // Security operations
    HttpResponse authenticateUser(const HttpRequest& request);
    HttpResponse refreshToken(const HttpRequest& request);
    HttpResponse logoutUser(const HttpRequest& request);
    
private:
    std::string extractVoterIdFromPath(const std::string& path) const;
    std::map<std::string, std::string> parseQueryParams(const std::string& query_string) const;
    HttpResponse createErrorResponse(int status_code, const std::string& message) const;
    HttpResponse createSuccessResponse(const std::string& data) const;
    bool validateVoterData(const std::map<std::string, std::string>& data) const;
    std::string serializeVoter(const Voter& voter) const;
    std::string serializeVoterList(const std::vector<std::shared_ptr<Voter>>& voters) const;
};

// API server coordinator
class ApiServerCoordinator {
private:
    std::unique_ptr<HttpServer> http_server;
    std::unique_ptr<VoterApiController> api_controller;
    
    // Configuration
    std::string server_host;
    uint16_t server_port;
    size_t worker_threads;
    bool enable_cors;
    std::string cors_origins;
    
public:
    ApiServerCoordinator(const std::string& host = "0.0.0.0", uint16_t port = 8080);
    ~ApiServerCoordinator();
    
    // Server management
    bool startServer();
    void stopServer();
    bool isServerRunning() const;
    
    // Configuration
    void setServerConfig(const std::string& host, uint16_t port);
    void setWorkerThreads(size_t count);
    void enableCORS(bool enable, const std::string& origins = "*");
    
    // Integration
    void setVoterRegistry(std::shared_ptr<VoterRegistry> registry);
    void setAnalyticsEngine(std::shared_ptr<AnalyticsEngine> analytics);
    void setSecurityManager(std::shared_ptr<SecurityManager> security);
    void setMLPredictor(std::shared_ptr<MLPredictor> ml);
    
    // API documentation
    std::string generateApiDocumentation() const;
    void exportApiDocumentation(const std::string& filename) const;
    
    // Statistics
    std::map<std::string, double> getApiStatistics() const;
    std::string getApiStatus() const;
    
private:
    void setupApiRoutes();
    void setupMiddleware();
    std::string generateOpenApiSpec() const;
};

} // namespace hft_voter
