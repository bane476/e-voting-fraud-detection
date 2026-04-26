#ifndef VOTING_SYSTEM_H
#define VOTING_SYSTEM_H

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

class FraudEngine;
class VoterRegistry;

// -----------------------------
// Data Models
// -----------------------------

struct Voter {
    std::string voterID;
    std::string deviceID;
    std::string ipAddress;
    double latitude{};
    double longitude{};
    long long timestamp{}; // registration or last activity time
};

struct Vote {
    std::string voterID;
    std::string candidateID;
    long long timestamp{};
};

struct VoteAttempt {
    std::string voterID;
    std::string candidateID;
    std::string deviceID;
    std::string ipAddress;
    long long timestamp{};
    bool authenticated{false};
    bool accepted{false};
    std::string rejectionReason;
};

// High-level coordinator for the e-voting process.
// It manages basic registration/voting and delegates fraud analysis
// to the FraudEngine.
class VotingSystem {
public:
    VotingSystem();
    ~VotingSystem();

    void registerVoter(const Voter& voter);
    bool castVote(const Vote& vote); // returns false if rejected

    const std::vector<Vote>& getVotes() const;
    const std::vector<VoteAttempt>& getVoteAttempts() const;

    // Expose FraudEngine for reporting/inspection (does not transfer ownership).
    FraudEngine* getFraudEngine();
    const FraudEngine* getFraudEngine() const;

    // Accessors for authentication / rejection stats.
    int getRejectedUnregistered() const { return rejectedUnregistered_; }
    int getRejectedUnderage() const { return rejectedUnderage_; }
    int getRejectedDuplicate() const { return rejectedDuplicate_; }

    // Read-only access to the internal voter registry (may be null).
    const VoterRegistry* getVoterRegistry() const { return voterRegistry_.get(); }

private:
    // Track whether a voter has already cast a vote.
    std::unordered_map<std::string, bool> hasVoted_;

    // Retain source voter metadata so audit logs can capture device/IP context.
    std::unordered_map<std::string, Voter> voterDirectory_;

    // Store all accepted votes.
    std::vector<Vote> votes_;

    // Store every attempt, accepted or rejected, for auditing.
    std::vector<VoteAttempt> voteAttempts_;

    // Fraud detection engine (lives in core).
    std::unique_ptr<FraudEngine> fraudEngine_;

    // Official registry of voters (authentication layer).
    std::unique_ptr<VoterRegistry> voterRegistry_;

    // Counters for rejected attempts (authentication layer).
    int rejectedUnregistered_{0};
    int rejectedUnderage_{0};
    int rejectedDuplicate_{0};
};

#endif // VOTING_SYSTEM_H
