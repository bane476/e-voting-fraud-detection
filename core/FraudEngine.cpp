#include "FraudEngine.h"
#include "GraphAnalyzer.h"
#include "VotingSystem.h" // for Voter, VoteAttempt

#include <algorithm>
#include <queue>

namespace {

std::vector<std::string> formatReasons(
    const std::unordered_map<std::string, int>& reasonCounts) {
    std::vector<std::pair<std::string, int>> ordered(reasonCounts.begin(), reasonCounts.end());
    std::sort(ordered.begin(), ordered.end(), [](const auto& a, const auto& b) {
        if (a.second != b.second) {
            return a.second > b.second;
        }
        return a.first < b.first;
    });

    std::vector<std::string> reasons;
    reasons.reserve(ordered.size());
    for (const auto& [reason, count] : ordered) {
        reasons.push_back(count > 1 ? reason + " x" + std::to_string(count) : reason);
    }
    return reasons;
}

} // namespace

FraudEngine::FraudEngine()
    : graphAnalyzer_(std::make_unique<GraphAnalyzer>()) {
}

FraudEngine::~FraudEngine() = default;

void FraudEngine::addReason(const std::string& voterID, const std::string& reason) {
    if (voterID.empty() || reason.empty()) {
        return;
    }
    ++reasonCounts_[voterID][reason];
}

bool FraudEngine::checkDuplicate(const std::string& voterID) {
    auto [it, inserted] = seenVoters_.insert(voterID);

    if (!inserted) {
        suspicionScore_[voterID] += 50;
        addReason(voterID, "ACCEPTED_DUPLICATE");
        return true;
    }

    suspicionScore_.try_emplace(voterID, 0);
    return false;
}

void FraudEngine::recordRejectedAttempt(const VoteAttempt& attempt) {
    if (attempt.voterID.empty()) {
        return;
    }

    int baseScore = 0;
    if (attempt.rejectionReason == "DUPLICATE") {
        baseScore = 50;
        addReason(attempt.voterID, "DUPLICATE_ATTEMPT");
    } else if (attempt.rejectionReason == "UNREGISTERED") {
        baseScore = 15;
        addReason(attempt.voterID, "UNREGISTERED_ATTEMPT");
    } else if (attempt.rejectionReason == "UNDERAGE") {
        baseScore = 10;
        addReason(attempt.voterID, "UNDERAGE_ATTEMPT");
    }

    int attemptCount = ++rejectedAttemptCount_[attempt.voterID];
    if (attemptCount > 1) {
        baseScore += 10;
        addReason(attempt.voterID, "REPEATED_REJECTION");
    }

    suspicionScore_[attempt.voterID] += baseScore;
}

bool FraudEngine::detectSpike(long long timestamp, const std::string& voterID) {
    timestampWindow_.emplace(timestamp, voterID);

    const long long earliestAllowed = timestamp - windowSizeSeconds_;
    while (!timestampWindow_.empty() && timestampWindow_.front().first < earliestAllowed) {
        timestampWindow_.pop();
    }

    const bool isSpike = timestampWindow_.size() > spikeThreshold_;

    if (isSpike) {
        if (!spikeWindowActive_) {
            ++spikeWindowsTriggered_;
        }
        suspicionScore_[voterID] += 20;
        addReason(voterID, "SPIKE_WINDOW");
    }
    spikeWindowActive_ = isSpike;

    return isSpike;
}

void FraudEngine::analyzeGraph(const std::vector<Voter>& voters) {
    if (!graphAnalyzer_) {
        return;
    }

    graphAnalyzer_->buildGraph(voters);
    auto components = graphAnalyzer_->analyzeComponents();

    totalClusters_ = static_cast<int>(components.size());
    largestClusterSize_ = 0;
    suspiciousClusters_ = 0;

    for (const auto& component : components) {
        const int size = static_cast<int>(component.voterIDs.size());
        largestClusterSize_ = std::max(largestClusterSize_, size);

        const bool suspiciousDeviceReuse = component.largestSharedDeviceGroup >= 2;
        const bool suspiciousIpSwarm = component.largestSharedIpGroup >= 20;
        const bool multiResourceCluster =
            component.sharedDeviceGroups > 0 &&
            (component.sharedIpGroups > 0 || size >= 5);

        if (!(suspiciousDeviceReuse || suspiciousIpSwarm || multiResourceCluster)) {
            continue;
        }

        ++suspiciousClusters_;

        int componentScore = 20;
        if (suspiciousDeviceReuse) {
            componentScore += 20;
        }
        if (suspiciousIpSwarm) {
            componentScore += 20;
        }
        if (multiResourceCluster) {
            componentScore += 10;
        }

        for (const auto& voterID : component.voterIDs) {
            suspicionScore_[voterID] += componentScore;
            if (suspiciousDeviceReuse) {
                addReason(voterID, "SHARED_DEVICE_CLUSTER");
            }
            if (suspiciousIpSwarm) {
                addReason(voterID, "SHARED_IP_SWARM");
            }
            if (multiResourceCluster) {
                addReason(voterID, "MULTI_RESOURCE_CLUSTER");
            }
        }
    }
}

std::vector<std::pair<std::string, int>> FraudEngine::getTopSuspicious(int k) const {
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

std::vector<SuspiciousVoterInfo> FraudEngine::getTopSuspiciousDetailed(int k) const {
    const auto topScores = getTopSuspicious(k);

    std::vector<SuspiciousVoterInfo> detailed;
    detailed.reserve(topScores.size());

    for (const auto& [voterID, score] : topScores) {
        SuspiciousVoterInfo info;
        info.voterID = voterID;
        info.score = score;

        const auto reasonIt = reasonCounts_.find(voterID);
        if (reasonIt != reasonCounts_.end()) {
            info.reasons = formatReasons(reasonIt->second);
        }

        detailed.push_back(std::move(info));
    }

    return detailed;
}
