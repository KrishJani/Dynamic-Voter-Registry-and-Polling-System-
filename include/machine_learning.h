#pragma once

#include <vector>
#include <map>
#include <string>
#include <memory>
#include <chrono>
#include <atomic>
#include <mutex>
#include <thread>
#include <queue>
#include <random>
#include <algorithm>
#include <numeric>
#include <cmath>

namespace hft_voter {

// Feature vector for ML models
class FeatureVector {
private:
    std::vector<double> features;
    std::vector<std::string> feature_names;
    
public:
    FeatureVector() = default;
    FeatureVector(const std::vector<double>& values, const std::vector<std::string>& names = {});
    
    void addFeature(const std::string& name, double value);
    double getFeature(const std::string& name) const;
    double getFeature(size_t index) const;
    void setFeature(const std::string& name, double value);
    void setFeature(size_t index, double value);
    
    const std::vector<double>& getValues() const;
    const std::vector<std::string>& getNames() const;
    size_t size() const;
    
    // Normalization
    void normalize();
    void standardize();
    FeatureVector normalized() const;
    FeatureVector standardized() const;
};

// Simple neural network implementation
class NeuralNetwork {
private:
    struct Layer {
        std::vector<std::vector<double>> weights;
        std::vector<double> biases;
        std::vector<double> activations;
        std::function<double(double)> activation_function;
        std::function<double(double)> activation_derivative;
    };
    
    std::vector<Layer> layers;
    double learning_rate;
    std::mt19937 rng;
    
public:
    NeuralNetwork(const std::vector<size_t>& layer_sizes, double lr = 0.01);
    
    // Forward and backward propagation
    std::vector<double> forward(const std::vector<double>& input);
    void backward(const std::vector<double>& input, const std::vector<double>& target);
    
    // Training
    void train(const std::vector<std::vector<double>>& inputs, 
               const std::vector<std::vector<double>>& targets, 
               size_t epochs = 100, size_t batch_size = 32);
    
    // Prediction
    std::vector<double> predict(const std::vector<double>& input);
    double predictProbability(const std::vector<double>& input, size_t class_index);
    
    // Model management
    void saveModel(const std::string& filename) const;
    void loadModel(const std::string& filename);
    void reset();
    
private:
    void initializeWeights();
    double sigmoid(double x) const;
    double sigmoidDerivative(double x) const;
    double relu(double x) const;
    double reluDerivative(double x) const;
};

// Random Forest for ensemble learning
class RandomForest {
private:
    struct DecisionTree {
        struct Node {
            bool is_leaf;
            size_t feature_index;
            double threshold;
            double prediction;
            std::unique_ptr<Node> left, right;
        };
        
        std::unique_ptr<Node> root;
        std::vector<std::string> feature_names;
        
        void buildTree(const std::vector<FeatureVector>& features, 
                      const std::vector<double>& targets,
                      const std::vector<size_t>& indices,
                      size_t max_depth = 10);
        double predict(const FeatureVector& features) const;
        double predictNode(const Node* node, const FeatureVector& features) const;
    };
    
    std::vector<std::unique_ptr<DecisionTree>> trees;
    std::vector<std::string> feature_names;
    size_t n_trees;
    size_t max_features;
    size_t max_depth;
    std::mt19937 rng;
    
public:
    RandomForest(size_t n_trees = 100, size_t max_features = 0, size_t max_depth = 10);
    
    void train(const std::vector<FeatureVector>& features, const std::vector<double>& targets);
    double predict(const FeatureVector& features) const;
    std::vector<double> predictProbabilities(const FeatureVector& features) const;
    
    // Feature importance
    std::map<std::string, double> getFeatureImportance() const;
    
    // Model management
    void saveModel(const std::string& filename) const;
    void loadModel(const std::string& filename);
};

// Anomaly detection using isolation forest
class IsolationForest {
private:
    struct IsolationTree {
        struct Node {
            bool is_leaf;
            size_t feature_index;
            double threshold;
            size_t size;
            std::unique_ptr<Node> left, right;
        };
        
        std::unique_ptr<Node> root;
        
        void buildTree(const std::vector<FeatureVector>& features, 
                      const std::vector<size_t>& indices,
                      size_t max_depth, size_t current_depth);
        double pathLength(const FeatureVector& features) const;
        double pathLengthNode(const Node* node, const FeatureVector& features, size_t depth) const;
    };
    
    std::vector<std::unique_ptr<IsolationTree>> trees;
    size_t n_trees;
    size_t max_samples;
    size_t max_depth;
    std::mt19937 rng;
    
public:
    IsolationForest(size_t n_trees = 100, size_t max_samples = 256, size_t max_depth = 8);
    
    void train(const std::vector<FeatureVector>& features);
    double calculateAnomalyScore(const FeatureVector& features) const;
    bool isAnomaly(const FeatureVector& features, double threshold = 0.5) const;
    
    // Batch prediction
    std::vector<double> calculateAnomalyScores(const std::vector<FeatureVector>& features) const;
    std::vector<bool> detectAnomalies(const std::vector<FeatureVector>& features, double threshold = 0.5) const;
};

// Voter behavior prediction system
class VoterBehaviorPredictor {
private:
    struct VoterProfile {
        std::string voter_id;
        FeatureVector features;
        std::vector<std::string> behavior_history;
        double risk_score;
        std::chrono::system_clock::time_point last_updated;
    };
    
    // ML models
    std::unique_ptr<NeuralNetwork> fraud_detection_model;
    std::unique_ptr<RandomForest> behavior_prediction_model;
    std::unique_ptr<IsolationForest> anomaly_detection_model;
    
    // Data storage
    std::map<std::string, VoterProfile> voter_profiles;
    mutable std::shared_mutex profiles_mtx;
    
    // Training data
    std::vector<FeatureVector> training_features;
    std::vector<double> training_targets;
    std::vector<FeatureVector> anomaly_training_data;
    
    // Background processing
    std::thread training_thread;
    std::atomic<bool> should_stop{false};
    std::queue<std::function<void()>> training_queue;
    std::mutex queue_mtx;
    std::condition_variable cv;
    
public:
    VoterBehaviorPredictor();
    ~VoterBehaviorPredictor();
    
    // Profile management
    void updateVoterProfile(const std::string& voter_id, const FeatureVector& features);
    VoterProfile getVoterProfile(const std::string& voter_id) const;
    void removeVoterProfile(const std::string& voter_id);
    
    // Feature extraction
    FeatureVector extractVoterFeatures(const std::string& voter_id, 
                                      const std::map<std::string, std::string>& context) const;
    FeatureVector extractBehaviorFeatures(const std::vector<std::string>& behavior_history) const;
    FeatureVector extractTemporalFeatures(const std::chrono::system_clock::time_point& timestamp) const;
    
    // Predictions
    double predictFraudProbability(const std::string& voter_id, 
                                  const std::map<std::string, std::string>& context);
    std::vector<std::string> predictVotingBehavior(const std::string& voter_id, 
                                                   const std::map<std::string, std::string>& context);
    double calculateRiskScore(const std::string& voter_id) const;
    bool detectAnomalousBehavior(const std::string& voter_id, 
                                const std::map<std::string, std::string>& context);
    
    // Batch operations
    std::vector<double> predictFraudProbabilities(const std::vector<std::string>& voter_ids);
    std::vector<double> calculateRiskScores(const std::vector<std::string>& voter_ids);
    std::vector<bool> detectAnomalousBehaviors(const std::vector<std::string>& voter_ids);
    
    // Model training
    void addTrainingExample(const FeatureVector& features, double target);
    void addAnomalyExample(const FeatureVector& features);
    void trainModels();
    void retrainModels();
    
    // Model evaluation
    double evaluateFraudDetectionModel(const std::vector<FeatureVector>& test_features,
                                      const std::vector<double>& test_targets) const;
    double evaluateBehaviorPredictionModel(const std::vector<FeatureVector>& test_features,
                                          const std::vector<double>& test_targets) const;
    double evaluateAnomalyDetectionModel(const std::vector<FeatureVector>& test_features) const;
    
    // Model management
    void saveModels(const std::string& base_filename) const;
    void loadModels(const std::string& base_filename);
    void exportModelMetrics(std::ostream& os) const;
    
    // Real-time learning
    void enableOnlineLearning(bool enable = true);
    void updateModelWithFeedback(const std::string& voter_id, bool was_fraudulent);
    
private:
    void trainingLoop();
    void processTrainingQueue();
    void initializeModels();
    std::vector<double> calculateFeatureImportance() const;
    void updateModelWeights(const std::vector<double>& gradients);
};

// Comprehensive ML system coordinator
class MLSystemCoordinator {
private:
    std::unique_ptr<VoterBehaviorPredictor> behavior_predictor;
    
    // Model performance tracking
    std::map<std::string, std::vector<double>> model_performance_history;
    std::map<std::string, std::atomic<double>> current_model_scores;
    mutable std::mutex performance_mtx;
    
    // A/B testing for model selection
    std::map<std::string, std::unique_ptr<VoterBehaviorPredictor>> alternative_models;
    std::map<std::string, double> model_weights;
    std::mt19937 rng;
    
public:
    MLSystemCoordinator();
    ~MLSystemCoordinator();
    
    // System management
    void initialize();
    void shutdown();
    
    // Prediction coordination
    double predictFraudRisk(const std::string& voter_id, 
                           const std::map<std::string, std::string>& context);
    std::vector<std::string> predictVoterBehavior(const std::string& voter_id,
                                                 const std::map<std::string, std::string>& context);
    bool detectAnomaly(const std::string& voter_id, 
                      const std::map<std::string, std::string>& context);
    
    // Model management
    void addAlternativeModel(const std::string& model_name, 
                           std::unique_ptr<VoterBehaviorPredictor> model);
    void setModelWeight(const std::string& model_name, double weight);
    void enableEnsemblePrediction(bool enable = true);
    
    // Performance monitoring
    void recordPredictionAccuracy(const std::string& model_name, double accuracy);
    void recordPredictionLatency(const std::string& model_name, 
                               const std::chrono::microseconds& latency);
    std::map<std::string, double> getModelPerformance() const;
    
    // Continuous learning
    void enableContinuousLearning(bool enable = true);
    void processFeedback(const std::string& voter_id, bool was_fraudulent, 
                        const std::map<std::string, std::string>& context);
    
    // Integration
    VoterBehaviorPredictor& getBehaviorPredictor();
    
private:
    std::string selectBestModel(const std::string& operation_type) const;
    double calculateEnsemblePrediction(const std::vector<double>& predictions, 
                                      const std::vector<double>& weights) const;
    void updateModelPerformance(const std::string& model_name, double performance);
};

} // namespace hft_voter
