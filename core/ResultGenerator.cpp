#include "ResultGenerator.h"
#include "FraudEngine.h"
#include "VotingSystem.h"   // for Vote
#include "VoterRegistry.h"  // for constituency lookup

#include <iostream>
#include <iomanip>
#include <algorithm>

#include <fstream>
#include <numeric>

void ResultGenerator::countVote(const Vote& vote) {
    rawVotes_.push_back(vote);
    ++rawCandidateVoteCount_[vote.candidateID];
}

void ResultGenerator::removeSuspiciousVotes(
    const std::unordered_map<std::string, int>& suspicionScore,
    int threshold,
    const VoterRegistry& registry) {
    cleanedCandidateVoteCount_.clear();
    constituencyResults_.clear();
    lastThreshold_ = threshold;

    for (const auto& vote : rawVotes_) {
        auto it = suspicionScore.find(vote.voterID);
        int score = (it != suspicionScore.end()) ? it->second : 0;
        if (score > threshold) {
            continue; // exclude suspicious voter
        }

        ++cleanedCandidateVoteCount_[vote.candidateID];

        const RegisteredVoter* rv = registry.find(vote.voterID);
        std::string constituency = rv ? rv->constituency : "Unknown";
        ++constituencyResults_[constituency][vote.candidateID];
    }
}

void ResultGenerator::printRawResults() const {
    std::cout << "\nRaw Results (All Accepted Votes)" << std::endl;
    std::cout << "------------------------------------------------------------" << std::endl;
    for (const auto& [candidate, count] : rawCandidateVoteCount_) {
        std::cout << std::left << std::setw(30) << candidate << ": " << count << std::endl;
    }
    
    std::string winner = getWinner(rawCandidateVoteCount_);
    std::cout << "\nRaw Winner                    : " << winner << std::endl;
    
    // Simple margin calculation
    if (rawCandidateVoteCount_.size() > 1) {
        std::vector<int> counts;
        for (const auto& [_, c] : rawCandidateVoteCount_) counts.push_back(c);
        std::sort(counts.rbegin(), counts.rend());
        std::cout << "Margin of Victory             : " << (counts[0] - counts[1]) << " votes" << std::endl;
    }
}

void ResultGenerator::printCleanedResults() const {
    std::cout << "\nCleaned Results (Threshold = " << lastThreshold_ << ")" << std::endl;
    std::cout << "------------------------------------------------------------" << std::endl;
    
    int rawTotal = 0;
    for (const auto& [_, count] : rawCandidateVoteCount_) rawTotal += count;
    int cleanedTotal = 0;
    for (const auto& [_, count] : cleanedCandidateVoteCount_) cleanedTotal += count;
    
    std::cout << std::left << std::setw(30) << "Votes Removed (Suspicious)" << ": " << (rawTotal - cleanedTotal) << std::endl;
    std::cout << std::left << std::setw(30) << "Remaining Valid Votes" << ": " << cleanedTotal << std::endl;
    std::cout << std::endl;

    for (const auto& [candidate, count] : cleanedCandidateVoteCount_) {
        std::cout << std::left << std::setw(30) << candidate << ": " << count << std::endl;
    }

    std::cout << "\nCleaned Winner                : " << getWinner(cleanedCandidateVoteCount_) << std::endl;
}

void ResultGenerator::printConstituencyWinners() const {
    std::cout << "\nConstituency Winners (Cleaned)" << std::endl;
    std::cout << "------------------------------------------------------------" << std::endl;

    for (const auto& [constituency, counts] : constituencyResults_) {
        if (counts.empty()) continue;
        std::cout << std::left << std::setw(30) << constituency << ": " << getWinner(counts) << std::endl;
    }
}

std::string ResultGenerator::getWinner(const std::unordered_map<std::string, int>& counts) const {
    if (counts.empty()) return "None";
    
    auto it = std::max_element(counts.begin(), counts.end(),
        [](const auto& a, const auto& b) { return a.second < b.second; });
    
    return it->first;
}

void ResultGenerator::printTurnoutAnalysis(const VoterRegistry& registry, double expectedTurnoutRate) const {
    std::cout << "\nTurnout Analysis" << std::endl;
    std::cout << "------------------------------------------------------------" << std::endl;
    
    int totalRegistered = registry.totalRegistered();
    int totalVotes = static_cast<int>(rawVotes_.size());
    double actualTurnout = (totalRegistered > 0) ? (static_cast<double>(totalVotes) / totalRegistered) : 0.0;
    
    std::cout << std::left << std::setw(30) << "Actual Turnout" << ": " << std::fixed << std::setprecision(2) << (actualTurnout * 100.0) << "%" << std::endl;
    std::cout << std::left << std::setw(30) << "Expected Turnout" << ": " << (expectedTurnoutRate * 100.0) << "%" << std::endl;
    
    double deviation = actualTurnout - expectedTurnoutRate;
    std::cout << std::left << std::setw(30) << "Deviation" << ": " << (deviation >= 0 ? "+" : "") << (deviation * 100.0) << "%" << std::endl;
    
    std::cout << "\nStatus                        : " << (std::abs(deviation) > 0.05 ? "ANOMALY DETECTED" : "NORMAL (Within expected range)") << std::endl;
}

void ResultGenerator::printFraudImpactReport() const {
    std::cout << "\nFraud Impact Assessment" << std::endl;
    std::cout << "------------------------------------------------------------" << std::endl;
    
    int rawTotal = 0;
    for (const auto& [_, count] : rawCandidateVoteCount_) rawTotal += count;
    int cleanedTotal = 0;
    for (const auto& [_, count] : cleanedCandidateVoteCount_) cleanedTotal += count;
    
    int removed = rawTotal - cleanedTotal;
    
    // Get raw margin
    int margin = 0;
    if (rawCandidateVoteCount_.size() > 1) {
        std::vector<int> counts;
        for (const auto& [_, c] : rawCandidateVoteCount_) counts.push_back(c);
        std::sort(counts.rbegin(), counts.rend());
        margin = counts[0] - counts[1];
    }

    std::cout << std::left << std::setw(30) << "Suspicious Votes / Margin" << ": " << removed << " / " << margin << std::endl;
    
    std::cout << std::left << std::setw(30) << "Outcome Stability" << ": ";
    if (removed > margin) {
        std::cout << "CRITICAL RISK" << std::endl;
        std::cout << "\nInterpretation:" << std::endl;
        std::cout << "Suspicious vote volume significantly exceeds margin of victory." << std::endl;
        std::cout << "Electoral outcome potentially compromised." << std::endl;
    } else {
        std::cout << "STABLE" << std::endl;
        std::cout << "\nInterpretation:" << std::endl;
        std::cout << "Suspicious votes are within the margin of victory." << std::endl;
        std::cout << "Outcome is likely secure." << std::endl;
    }
}

void ResultGenerator::toJSON(const std::string& filePath,
                            int population,
                            int attempted,
                            int loggedAttempts,
                            int accepted,
                            int rejectedUnregistered,
                            int rejectedDuplicate,
                            int rejectedUnderage,
                            double turnoutPercent,
                            bool fraudDetected,
                            int suspiciousCount,
                            int spikeWindowsTriggered,
                            double processTimeSec,
                                            double graphTimeSec,
                                            double voterMemMB,
                                            double voteMemMB,
                                                            double registryMemMB,
                                                            const std::unordered_map<long long, int>& perMinuteVotes,
                                                            int totalClusters,
                                                            int largestClusterSize,
                                                            int suspiciousClusters,
                                                            const std::vector<SuspiciousVoterInfo>& topSuspicious) const {
                                                std::ofstream out(filePath);
                                                if (!out.is_open()) return;
                                            
                                                out << "{\n";
                                                out << "  \"population\": " << population << ",\n";
                                                out << "  \"attemptedVotes\": " << attempted << ",\n";
                                                out << "  \"loggedAttempts\": " << loggedAttempts << ",\n";
                                                out << "  \"acceptedVotes\": " << accepted << ",\n";
                                                out << "  \"rejectionCounts\": {\n";
                                                out << "    \"unregistered\": " << rejectedUnregistered << ",\n";
                                                out << "    \"duplicate\": " << rejectedDuplicate << ",\n";
                                                out << "    \"underage\": " << rejectedUnderage << "\n";
                                                out << "  },\n";
                                                out << "  \"turnoutPercent\": " << turnoutPercent << ",\n";
                                                out << "  \"fraudDetected\": " << (fraudDetected ? "true" : "false") << ",\n";
                                                out << "  \"suspiciousCount\": " << suspiciousCount << ",\n";
                                                out << "  \"spikeWindowsTriggered\": " << spikeWindowsTriggered << ",\n";
                                                out << "  \"graphClusters\": {\n";
                                                out << "    \"total\": " << totalClusters << ",\n";
                                                out << "    \"largestSize\": " << largestClusterSize << ",\n";
                                                out << "    \"suspiciousCount\": " << suspiciousClusters << "\n";
                                                out << "  },\n";
                                                out << "  \"topSuspicious\": [\n";
                                                for (std::size_t i = 0; i < topSuspicious.size(); ++i) {
                                                    const auto& voter = topSuspicious[i];
                                                    out << "    {\n";
                                                    out << "      \"voterID\": \"" << voter.voterID << "\",\n";
                                                    out << "      \"score\": " << voter.score << ",\n";
                                                    out << "      \"reasons\": [";
                                                    for (std::size_t j = 0; j < voter.reasons.size(); ++j) {
                                                        if (j > 0) {
                                                            out << ", ";
                                                        }
                                                        out << "\"" << voter.reasons[j] << "\"";
                                                    }
                                                    out << "]\n";
                                                    out << "    }";
                                                    if (i + 1 < topSuspicious.size()) {
                                                        out << ",";
                                                    }
                                                    out << "\n";
                                                }
                                                out << "  ],\n";
                                                out << "  \"timeline\": {\n";                                bool firstT = true;
                                for (const auto& [minute, count] : perMinuteVotes) {
                                    if (!firstT) out << ",\n";
                                    out << "    \"" << minute << "\": " << count;
                                    firstT = false;
                                }
                                out << "\n  },\n";
                                out << "  \"rawResults\": {\n";    bool first = true;
    for (const auto& [cand, count] : rawCandidateVoteCount_) {
        if (!first) out << ",\n";
        out << "    \"" << cand << "\": " << count;
        first = false;
    }
    out << "\n  },\n";
    out << "  \"cleanedResults\": {\n";
    first = true;
    for (const auto& [cand, count] : cleanedCandidateVoteCount_) {
        if (!first) out << ",\n";
        out << "    \"" << cand << "\": " << count;
        first = false;
    }
    out << "\n  },\n";
    
    // Fraud Influence Score (Ratio of suspicious votes to margin)
    int rawMargin = 0;
    if (rawCandidateVoteCount_.size() > 1) {
        std::vector<int> counts;
        for (const auto& [_, c] : rawCandidateVoteCount_) counts.push_back(c);
        std::sort(counts.rbegin(), counts.rend());
        rawMargin = counts[0] - counts[1];
    }
    int removed = accepted - (int)std::accumulate(cleanedCandidateVoteCount_.begin(), cleanedCandidateVoteCount_.end(), 0, [](int sum, const auto& p) { return sum + p.second; });
    double influenceScore = (rawMargin > 0) ? (static_cast<double>(removed) / rawMargin) : (removed > 0 ? 1.0 : 0.0);
    
    out << "  \"fraudInfluenceScore\": " << influenceScore << ",\n";
    out << "  \"performanceMetrics\": {\n";
    out << "    \"processTimeSec\": " << processTimeSec << ",\n";
    out << "    \"graphTimeSec\": " << graphTimeSec << ",\n";
    out << "    \"memoryMB\": {\n";
    out << "      \"voterData\": " << voterMemMB << ",\n";
    out << "      \"voteData\": " << voteMemMB << ",\n";
    out << "      \"registryLayer\": " << registryMemMB << "\n";
    out << "    }\n";
    out << "  }\n";
    out << "}\n";
}

