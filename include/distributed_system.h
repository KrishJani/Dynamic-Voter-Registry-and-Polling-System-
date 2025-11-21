#pragma once

#include <string>
#include <vector>
#include <map>
#include <chrono>
#include <atomic>
#include <mutex>
#include <thread>
#include <queue>
#include <functional>
#include <future>
#include <condition_variable>
#include <random>
#include <algorithm>

namespace hft_voter {

// Raft consensus algorithm implementation
class RaftNode {
public:
    enum class State {
        FOLLOWER,
        CANDIDATE,
        LEADER
    };
    
    enum class LogEntryType {
        VOTER_REGISTRATION,
        VOTER_UPDATE,
        VOTER_DELETION,
        CONFIGURATION_CHANGE
    };
    
    struct LogEntry {
        uint64_t term;
        uint64_t index;
        LogEntryType type;
        std::string data;
        std::chrono::system_clock::time_point timestamp;
    };
    
private:
    // Node identity
    std::string node_id;
    std::vector<std::string> peer_addresses;
    
    // Raft state
    std::atomic<State> current_state{State::FOLLOWER};
    std::atomic<uint64_t> current_term{0};
    std::atomic<uint64_t> voted_for{0};
    std::atomic<uint64_t> commit_index{0};
    std::atomic<uint64_t> last_applied{0};
    
    // Leader state
    std::map<std::string, uint64_t> next_index;
    std::map<std::string, uint64_t> match_index;
    
    // Log
    std::vector<LogEntry> log_entries;
    mutable std::shared_mutex log_mtx;
    
    // Timing
    std::chrono::system_clock::time_point last_heartbeat;
    std::chrono::milliseconds election_timeout;
    std::chrono::milliseconds heartbeat_interval;
    
    // Threading
    std::thread raft_thread;
    std::atomic<bool> should_stop{false};
    std::mutex cv_mutex;
    std::condition_variable cv;
    
    // Callbacks
    std::function<void(const LogEntry&)> apply_callback;
    
public:
    RaftNode(const std::string& id, const std::vector<std::string>& peers);
    ~RaftNode();
    
    // Raft operations
    bool start();
    void stop();
    bool proposeEntry(const LogEntryType& type, const std::string& data);
    
    // RPC handlers
    bool handleVoteRequest(uint64_t term, const std::string& candidate_id, 
                          uint64_t last_log_index, uint64_t last_log_term);
    bool handleVoteResponse(uint64_t term, bool vote_granted);
    bool handleAppendEntries(uint64_t term, const std::string& leader_id,
                            uint64_t prev_log_index, uint64_t prev_log_term,
                            const std::vector<LogEntry>& entries, uint64_t leader_commit);
    
    // State queries
    State getState() const;
    uint64_t getCurrentTerm() const;
    bool isLeader() const;
    std::string getLeaderId() const;
    
    // Log operations
    std::vector<LogEntry> getLogEntries(uint64_t start_index, uint64_t end_index) const;
    uint64_t getLastLogIndex() const;
    uint64_t getLastLogTerm() const;
    
    // Configuration
    void setApplyCallback(const std::function<void(const LogEntry&)>& callback);
    void setElectionTimeout(std::chrono::milliseconds timeout);
    void setHeartbeatInterval(std::chrono::milliseconds interval);
    
private:
    void raftLoop();
    void startElection();
    void becomeLeader();
    void becomeFollower(uint64_t term);
    void sendHeartbeats();
    void replicateLog();
    bool isLogUpToDate(uint64_t last_log_index, uint64_t last_log_term) const;
    void applyCommittedEntries();
};

// Distributed voter registry with consensus
class DistributedVoterRegistry {
private:
    std::unique_ptr<RaftNode> raft_node;
    std::map<std::string, std::shared_ptr<Voter>> local_cache;
    mutable std::shared_mutex cache_mtx;
    
    // Consistency tracking
    std::atomic<uint64_t> last_applied_index{0};
    std::map<std::string, std::chrono::system_clock::time_point> last_seen;
    
public:
    DistributedVoterRegistry(const std::string& node_id, const std::vector<std::string>& peers);
    ~DistributedVoterRegistry();
    
    // Distributed operations
    std::future<bool> insertVoter(const std::string& id, const std::string& name, 
                                 const std::string& addr, int age, char gender);
    std::future<std::shared_ptr<Voter>> findVoter(const std::string& id);
    std::future<bool> updateVoter(const std::string& id, const std::function<void(Voter&)>& updater);
    std::future<bool> removeVoter(const std::string& id);
    
    // Consistency operations
    void syncWithLeader();
    std::vector<std::string> getInconsistentVoters() const;
    void repairInconsistency(const std::string& voter_id);
    
    // Cluster management
    bool addPeer(const std::string& peer_address);
    bool removePeer(const std::string& peer_address);
    std::vector<std::string> getClusterMembers() const;
    std::string getClusterStatus() const;
    
    // Performance metrics
    double getConsensusLatency() const;
    uint64_t getCommittedOperations() const;
    uint64_t getPendingOperations() const;
    
private:
    void applyLogEntry(const RaftNode::LogEntry& entry);
    std::string serializeVoter(const Voter& voter) const;
    std::shared_ptr<Voter> deserializeVoter(const std::string& data) const;
};

// Network communication layer
class NetworkManager {
public:
    struct Message {
        std::string from_node;
        std::string to_node;
        std::string message_type;
        std::string payload;
        std::chrono::system_clock::time_point timestamp;
        uint64_t sequence_number;
    };
    
private:
    std::string node_id;
    std::map<std::string, std::string> node_addresses;
    
    // Message handling
    std::map<std::string, std::function<void(const Message&)>> message_handlers;
    std::queue<Message> incoming_messages;
    std::mutex message_mtx;
    std::condition_variable message_cv;
    
    // Network threads
    std::thread receiver_thread;
    std::thread sender_thread;
    std::atomic<bool> should_stop{false};
    
    // Reliability
    std::map<uint64_t, std::chrono::system_clock::time_point> pending_acks;
    std::atomic<uint64_t> next_sequence{1};
    
public:
    NetworkManager(const std::string& id);
    ~NetworkManager();
    
    // Network operations
    bool start(const std::string& listen_address);
    void stop();
    bool sendMessage(const std::string& to_node, const std::string& message_type, 
                    const std::string& payload);
    bool broadcastMessage(const std::string& message_type, const std::string& payload);
    
    // Message handling
    void registerMessageHandler(const std::string& message_type, 
                               const std::function<void(const Message&)>& handler);
    void unregisterMessageHandler(const std::string& message_type);
    
    // Node management
    void addNode(const std::string& node_id, const std::string& address);
    void removeNode(const std::string& node_id);
    std::vector<std::string> getConnectedNodes() const;
    
    // Reliability
    void enableReliableDelivery(bool enable = true);
    void setRetryTimeout(std::chrono::milliseconds timeout);
    void setMaxRetries(int max_retries);
    
    // Statistics
    uint64_t getMessagesSent() const;
    uint64_t getMessagesReceived() const;
    uint64_t getMessagesLost() const;
    double getNetworkLatency() const;
    
private:
    void receiverLoop();
    void senderLoop();
    void processIncomingMessages();
    void handleAcknowledgment(const Message& msg);
    void resendUnacknowledgedMessages();
};

// Cluster coordinator for managing distributed operations
class ClusterCoordinator {
private:
    std::unique_ptr<DistributedVoterRegistry> distributed_registry;
    std::unique_ptr<NetworkManager> network_manager;
    
    // Load balancing
    std::map<std::string, std::atomic<uint64_t>> node_load;
    std::map<std::string, std::chrono::system_clock::time_point> node_health;
    mutable std::mutex load_mtx;
    
    // Failover
    std::string primary_node;
    std::vector<std::string> backup_nodes;
    std::atomic<bool> failover_in_progress{false};
    
public:
    ClusterCoordinator(const std::string& node_id, const std::vector<std::string>& peers);
    ~ClusterCoordinator();
    
    // Cluster operations
    bool startCluster();
    void stopCluster();
    bool joinCluster(const std::string& existing_node_address);
    void leaveCluster();
    
    // Load balancing
    std::string selectOptimalNode(const std::string& operation_type) const;
    void updateNodeLoad(const std::string& node_id, uint64_t load);
    void redistributeLoad();
    
    // Health monitoring
    void checkNodeHealth();
    std::vector<std::string> getHealthyNodes() const;
    std::vector<std::string> getUnhealthyNodes() const;
    void markNodeUnhealthy(const std::string& node_id);
    
    // Failover
    void initiateFailover();
    bool isFailoverInProgress() const;
    std::string getCurrentPrimary() const;
    
    // Integration
    DistributedVoterRegistry& getDistributedRegistry();
    NetworkManager& getNetworkManager();
    
private:
    void healthCheckLoop();
    void loadBalancingLoop();
    void failoverLoop();
    bool isNodeHealthy(const std::string& node_id) const;
};

} // namespace hft_voter
