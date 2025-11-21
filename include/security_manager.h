#pragma once

#include <string>
#include <vector>
#include <map>
#include <chrono>
#include <atomic>
#include <mutex>
#include <random>
#include <openssl/evp.h>
#include <openssl/rsa.h>
#include <openssl/pem.h>
#include <openssl/rand.h>
#include <openssl/sha.h>

namespace hft_voter {

// Cryptographic hash functions
class HashManager {
private:
    static constexpr size_t SHA256_SIZE = 32;
    static constexpr size_t SALT_SIZE = 16;
    
public:
    static std::string sha256(const std::string& input);
    static std::string sha256WithSalt(const std::string& input, const std::string& salt);
    static std::string generateSalt();
    static bool verifyHash(const std::string& input, const std::string& salt, const std::string& hash);
};

// Digital signature system
class DigitalSignature {
private:
    EVP_PKEY* private_key;
    EVP_PKEY* public_key;
    
public:
    DigitalSignature();
    ~DigitalSignature();
    
    bool generateKeyPair();
    std::string sign(const std::string& data);
    bool verify(const std::string& data, const std::string& signature);
    std::string getPublicKeyPEM() const;
    void loadPrivateKey(const std::string& pem_data);
    void loadPublicKey(const std::string& pem_data);
};

// AES encryption/decryption
class AESEncryption {
private:
    static constexpr size_t KEY_SIZE = 32; // 256-bit key
    static constexpr size_t IV_SIZE = 16;  // 128-bit IV
    static constexpr size_t BLOCK_SIZE = 16;
    
    std::array<unsigned char, KEY_SIZE> key;
    
public:
    AESEncryption();
    AESEncryption(const std::string& password);
    
    std::string encrypt(const std::string& plaintext);
    std::string decrypt(const std::string& ciphertext);
    void generateKeyFromPassword(const std::string& password);
    std::string getKeyBase64() const;
    void setKeyFromBase64(const std::string& key_b64);
};

// Access control and permissions
class AccessControl {
public:
    enum class Permission {
        READ_VOTER,
        WRITE_VOTER,
        DELETE_VOTER,
        ANALYTICS_READ,
        ANALYTICS_WRITE,
        ADMIN_OPERATIONS,
        SECURITY_AUDIT
    };
    
    enum class Role {
        READER,
        OPERATOR,
        ANALYST,
        ADMIN,
        AUDITOR
    };
    
private:
    struct User {
        std::string username;
        std::string password_hash;
        std::string salt;
        Role role;
        std::vector<Permission> permissions;
        std::chrono::system_clock::time_point last_login;
        bool is_active;
    };
    
    std::map<std::string, User> users;
    mutable std::shared_mutex mtx;
    
public:
    bool createUser(const std::string& username, const std::string& password, Role role);
    bool authenticateUser(const std::string& username, const std::string& password);
    bool hasPermission(const std::string& username, Permission permission) const;
    bool changeUserRole(const std::string& username, Role new_role);
    void deactivateUser(const std::string& username);
    std::vector<std::string> getUsersByRole(Role role) const;
    void updateLastLogin(const std::string& username);
};

// Security audit logger
class SecurityAuditLogger {
private:
    struct AuditEntry {
        std::chrono::system_clock::time_point timestamp;
        std::string username;
        std::string operation;
        std::string resource;
        std::string result;
        std::string ip_address;
        std::string user_agent;
    };
    
    std::vector<AuditEntry> audit_log;
    mutable std::mutex mtx;
    std::ofstream log_file;
    
public:
    SecurityAuditLogger(const std::string& log_filename = "security_audit.log");
    ~SecurityAuditLogger();
    
    void logAccess(const std::string& username, const std::string& operation, 
                   const std::string& resource, bool success, 
                   const std::string& ip_address = "", const std::string& user_agent = "");
    void logSecurityEvent(const std::string& event_type, const std::string& description, 
                         const std::string& severity = "INFO");
    std::vector<AuditEntry> getAuditTrail(const std::chrono::hours& duration) const;
    void exportAuditLog(const std::string& filename) const;
};

// Comprehensive security manager
class SecurityManager {
private:
    DigitalSignature signature_system;
    AESEncryption encryption_system;
    AccessControl access_control;
    SecurityAuditLogger audit_logger;
    
    // Security monitoring
    std::map<std::string, std::atomic<uint32_t>> failed_attempts;
    std::map<std::string, std::chrono::system_clock::time_point> last_attempt;
    mutable std::mutex security_mtx;
    
    static constexpr uint32_t MAX_FAILED_ATTEMPTS = 5;
    static constexpr std::chrono::minutes LOCKOUT_DURATION{15};
    
public:
    SecurityManager();
    
    // Authentication and authorization
    bool authenticateUser(const std::string& username, const std::string& password);
    bool authorizeOperation(const std::string& username, AccessControl::Permission permission);
    std::string generateSessionToken(const std::string& username);
    bool validateSessionToken(const std::string& token, std::string& username);
    
    // Data protection
    std::string encryptSensitiveData(const std::string& data);
    std::string decryptSensitiveData(const std::string& encrypted_data);
    std::string signData(const std::string& data);
    bool verifyDataSignature(const std::string& data, const std::string& signature);
    
    // Security monitoring
    void recordFailedLogin(const std::string& username, const std::string& ip_address);
    bool isAccountLocked(const std::string& username) const;
    void recordSuspiciousActivity(const std::string& username, const std::string& activity);
    std::vector<std::string> getSuspiciousUsers() const;
    
    // Audit and compliance
    void logSecurityEvent(const std::string& event, const std::string& details);
    std::vector<SecurityAuditLogger::AuditEntry> getSecurityAuditTrail() const;
    void generateSecurityReport(std::ostream& os) const;
    
    // Key management
    void rotateEncryptionKeys();
    void backupKeys(const std::string& backup_path);
    void restoreKeys(const std::string& backup_path);
    
    // Integration
    AccessControl& getAccessControl();
    SecurityAuditLogger& getAuditLogger();
    
private:
    void cleanupExpiredLockouts();
    std::string generateSecureToken();
    bool isPasswordStrong(const std::string& password) const;
};

} // namespace hft_voter
