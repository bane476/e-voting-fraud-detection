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
struct VoteAttempt;
class GraphAnalyzer;
class MerkleTree;

struct SuspiciousVoterInfo {
    std::string voterID;
    int score{};
    std::vector<std::string> reasons;
};

// Central fraud detection engine.
// It does NOT own or store votes; it consumes data and maintains
// lightweight state for detection algorithms and suspicion scoring.
class FraudEngine {
public:
    FraudEngine();
    ~FraudEngine();

    bool checkDuplicate(const std::string& voterID);
    void recordRejectedAttempt(const VoteAttempt& attempt);
    bool detectSpike(long long timestamp, const std::string& voterID);
    void analyzeGraph(const std::vector<Voter>& voters);

    std::vector<std::pair<std::string, int>> getTopSuspicious(int k) const;
    std::vector<SuspiciousVoterInfo> getTopSuspiciousDetailed(int k) const;

    const std::unordered_map<std::string, int>& suspicionScore() const {
        return suspicionScore_;
    }

    int spikeWindowsTriggered() const { return spikeWindowsTriggered_; }
    int totalClusters() const { return totalClusters_; }
    int largestClusterSize() const { return largestClusterSize_; }
    int suspiciousClusters() const { return suspiciousClusters_; }

private:
    void addReason(const std::string& voterID, const std::string& reason);

    std::unordered_set<std::string> seenVoters_;
    std::unordered_map<std::string, int> rejectedAttemptCount_;
    std::unordered_map<std::string, std::unordered_map<std::string, int>> reasonCounts_;

    std::queue<std::pair<long long, std::string>> timestampWindow_;
    long long windowSizeSeconds_{60};
    std::size_t spikeThreshold_{100};
    bool spikeWindowActive_{false};
    int spikeWindowsTriggered_{0};

    std::unique_ptr<GraphAnalyzer> graphAnalyzer_;

    int totalClusters_{0};
    int largestClusterSize_{0};
    int suspiciousClusters_{0};

    std::unordered_map<std::string, int> suspicionScore_;
};

#endif // FRAUD_ENGINE_H
