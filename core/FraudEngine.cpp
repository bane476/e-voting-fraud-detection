#include "FraudEngine.h"
#include "GraphAnalyzer.h"
#include "VotingSystem.h" // for Voter

#include <algorithm>
#include <queue>
#include <unordered_set>

FraudEngine::FraudEngine()
    : graphAnalyzer_(std::make_unique<GraphAnalyzer>()) {
}

FraudEngine::~FraudEngine() = default;

// 🧩 FEATURE 1 — Duplicate Vote Detection
bool FraudEngine::checkDuplicate(const std::string& voterID) {
    auto [it, inserted] = seenVoters_.insert(voterID);

    if (!inserted) {
        // Duplicate detected.
        suspicionScore_[voterID] += 50;
        return true;
    }

    // First time this voterID is seen.
    if (suspicionScore_.find(voterID) == suspicionScore_.end()) {
        suspicionScore_[voterID] = 0;
    }
    return false;
}

// ⏳ FEATURE 2 — Vote Spike Detection (Sliding Window)
bool FraudEngine::detectSpike(long long timestamp, const std::string& voterID) {
    // Push the new (timestamp, voterID) pair.
    timestampWindow_.emplace(timestamp, voterID);

    // Remove timestamps that fall outside the [timestamp - windowSize, timestamp] window.
    const long long earliestAllowed = timestamp - windowSizeSeconds_;
    while (!timestampWindow_.empty() && timestampWindow_.front().first < earliestAllowed) {
        timestampWindow_.pop();
    }

    const bool isSpike = timestampWindow_.size() > spikeThreshold_;

    if (isSpike) {
        // If we are in a spike window, add +20 suspicion to the CURRENT voter.
        // (Previously we added to everyone in the window, which caused score explosion).
        suspicionScore_[voterID] += 20;
    }

    return isSpike;
}

// 🕸 FEATURE 3 — Graph-Based Bot Detection
void FraudEngine::analyzeGraph(const std::vector<Voter>& voters) {
    if (!graphAnalyzer_) {
        return;
    }

    graphAnalyzer_->buildGraph(voters);
    auto components = graphAnalyzer_->findConnectedComponents();

    totalClusters_ = static_cast<int>(components.size());
    largestClusterSize_ = 0;
    suspiciousClusters_ = 0;

    const std::size_t clusterThreshold = 5;
    for (const auto& comp : components) {
        int sz = static_cast<int>(comp.size());
        if (sz > largestClusterSize_) {
            largestClusterSize_ = sz;
        }

        if (sz > clusterThreshold) {
            suspiciousClusters_++;
            for (const auto& voterID : comp) {
                suspicionScore_[voterID] += 40;
            }
        }
    }
}

// 📊 FEATURE 4 — Suspicion Ranking
std::vector<std::pair<std::string, int>> FraudEngine::getTopSuspicious(int k) const {
    // Build a max-heap using (score, voterID).
    using Entry = std::pair<int, std::string>;
    std::priority_queue<Entry> maxHeap;

    for (const auto& [voterID, score] : suspicionScore_) {
        maxHeap.emplace(score, voterID);
    }

    std::vector<std::pair<std::string, int>> topK;
    topK.reserve(static_cast<std::size_t>(k));

    while (k-- > 0 && !maxHeap.empty()) {
        const auto [score, voterID] = maxHeap.top();
        maxHeap.pop();
        topK.emplace_back(voterID, score);
    }

    return topK;
}

