#include "ResultGenerator.h"
#include "VotingSystem.h"   // for Vote
#include "VoterRegistry.h"  // for constituency lookup

#include <iostream>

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
    std::cout << "\nRaw Election Results (all accepted votes):\n";
    for (const auto& [candidate, count] : rawCandidateVoteCount_) {
        std::cout << "  Candidate " << candidate << " -> " << count << " votes\n";
    }
}

void ResultGenerator::printCleanedResults() const {
    std::cout << "\nCleaned Election Results (excluding voters with suspicionScore > "
              << lastThreshold_ << "):\n";
    for (const auto& [candidate, count] : cleanedCandidateVoteCount_) {
        std::cout << "  Candidate " << candidate << " -> " << count << " votes\n";
    }
}

void ResultGenerator::printConstituencyWinners() const {
    std::cout << "\nConstituency Winners (cleaned results):\n";

    for (const auto& [constituency, counts] : constituencyResults_) {
        if (counts.empty()) {
            continue;
        }

        std::string bestCandidate;
        int bestCount = -1;

        for (const auto& [candidate, count] : counts) {
            if (count > bestCount) {
                bestCount = count;
                bestCandidate = candidate;
            }
        }

        std::cout << "  Constituency " << constituency << " winner: "
                  << bestCandidate << " (" << bestCount << " votes)\n";
    }
}

