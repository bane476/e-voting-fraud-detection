#ifndef FRAUD_ENGINE_H
#define FRAUD_ENGINE_H

#include <memory>
#include <queue>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

struct Voter;
struct Vote;
class GraphAnalyzer;
class MerkleTree;

// Central fraud detection engine.
// It does NOT own or store votes; it consumes data and maintains
// lightweight state for detection algorithms and suspicion scoring.
class FraudEngine {
public:
    FraudEngine();
    ~FraudEngine();

    // 🧩 FEATURE 1 — Duplicate Vote Detection
    // Returns true if this voterID is a duplicate (i.e., has been seen before).
    // Also updates internal suspicion score (+50 on duplicate).
    bool checkDuplicate(const std::string& voterID);

    // ⏳ FEATURE 2 — Vote Spike Detection (Sliding Window)
    // Returns true if the number of votes in the last 60 seconds
    // exceeds the configured threshold. Also adds +20 suspicion to
    // all voters whose votes are in the current window when a spike
    // is detected.
    bool detectSpike(long long timestamp, const std::string& voterID);

    // 🕸 FEATURE 3 — Graph-Based Bot Detection
    // Analyze voter relationships via shared IPs / devices and
    // add +40 suspicion to voters in large connected components.
    void analyzeGraph(const std::vector<Voter>& voters);

    // 📊 FEATURE 4 — Suspicion Ranking
    // Returns the top-k most suspicious voters as (voterID, score) pairs,
    // ranked from highest to lowest suspicion.
    std::vector<std::pair<std::string, int>> getTopSuspicious(int k) const;

    // Accessor for testing / further integration.
    const std::unordered_map<std::string, int>& suspicionScore() const {
        return suspicionScore_;
    }

    // Graph Cluster Metrics
    int totalClusters() const { return totalClusters_; }
    int largestClusterSize() const { return largestClusterSize_; }
    int suspiciousClusters() const { return suspiciousClusters_; }

private:
    // FEATURE 1: track seen voters for duplicate detection.
    std::unordered_set<std::string> seenVoters_;

    // FEATURE 2: timestamps for spike detection (sliding window).
    // Store (timestamp, voterID) pairs so we can reward suspicion.
    std::queue<std::pair<long long, std::string>> timestampWindow_;
    long long windowSizeSeconds_{60};
    std::size_t spikeThreshold_{100};

    // Graph-based analyzer (owned by FraudEngine).
    std::unique_ptr<GraphAnalyzer> graphAnalyzer_;

    // Cluster Metrics
    int totalClusters_{0};
    int largestClusterSize_{0};
    int suspiciousClusters_{0};

    // Suspicion scores aggregated from all features.
    std::unordered_map<std::string, int> suspicionScore_;
};

#endif // FRAUD_ENGINE_H

