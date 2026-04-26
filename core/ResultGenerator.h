#ifndef RESULT_GENERATOR_H
#define RESULT_GENERATOR_H

#include <string>
#include <unordered_map>
#include <vector>

struct Vote;
struct SuspiciousVoterInfo;
class VoterRegistry;

// Generates raw and "cleaned" election results based on accepted votes
// and fraud suspicion scores.
class ResultGenerator {
public:
    // Record a single accepted vote into the raw results.
    void countVote(const Vote& vote);

    // Build cleaned results by excluding voters whose suspicion score
    // exceeds the given threshold. Also builds constituency-level results.
    void removeSuspiciousVotes(const std::unordered_map<std::string, int>& suspicionScore,
                               int threshold,
                               const VoterRegistry& registry);

    // Print candidate vote counts for all accepted votes.
    void printRawResults() const;

    // Print candidate vote counts after excluding suspicious voters.
    void printCleanedResults() const;

    // Print per-constituency winners based on cleaned results.
    void printConstituencyWinners() const;

    // Print turnout analysis (Expected vs Observed).
    void printTurnoutAnalysis(const VoterRegistry& registry, double expectedTurnoutRate) const;

    // Print fraud impact report (removed votes, percentage, winner change).
    void printFraudImpactReport() const;

    // Getters for sensitivity analysis
    const std::unordered_map<std::string, int>& getRawCandidateCounts() const { return rawCandidateVoteCount_; }
    const std::unordered_map<std::string, int>& getCleanedCandidateCounts() const { return cleanedCandidateVoteCount_; }
    std::string getCleanedWinner() const { return getWinner(cleanedCandidateVoteCount_); }

    // Export simulation results to JSON.
    void toJSON(const std::string& filePath, 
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
                const std::vector<SuspiciousVoterInfo>& topSuspicious) const;

private:
    // Helper to find the winner from a candidate->votes map.
    std::string getWinner(const std::unordered_map<std::string, int>& counts) const;

    // All accepted votes (raw).
    std::vector<Vote> rawVotes_;

    // Candidate -> vote count for raw results.
    std::unordered_map<std::string, int> rawCandidateVoteCount_;

    // Candidate -> vote count for cleaned results.
    std::unordered_map<std::string, int> cleanedCandidateVoteCount_;

    // Constituency -> (candidate -> votes) for cleaned results.
    std::unordered_map<std::string, std::unordered_map<std::string, int>> constituencyResults_;

    int lastThreshold_{0};
};

#endif // RESULT_GENERATOR_H

