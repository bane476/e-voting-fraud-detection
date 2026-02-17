#include "VotingSystem.h"
#include "FraudEngine.h"

#include <memory>

VotingSystem::VotingSystem()
    : fraudEngine_(std::make_unique<FraudEngine>()) {
}

VotingSystem::~VotingSystem() = default;

void VotingSystem::registerVoter(const Voter& voter) {
    // Ensure each voterID is tracked; re-registration does not reset status.
    if (hasVoted_.find(voter.voterID) == hasVoted_.end()) {
        hasVoted_[voter.voterID] = false;
    }
}

bool VotingSystem::castVote(const Vote& vote) {
    auto it = hasVoted_.find(vote.voterID);

    // Notify FraudEngine of this voting attempt (even if it will be rejected).
    if (fraudEngine_) {
        fraudEngine_->checkDuplicate(vote.voterID);
        fraudEngine_->detectSpike(vote.timestamp, vote.voterID);
    }

    // Voter must be registered and must not have voted before to accept.
    if (it == hasVoted_.end()) {
        return false; // unregistered voter
    }
    if (it->second) {
        return false; // double voting attempt
    }

    // Accept vote.
    votes_.push_back(vote);
    it->second = true;
    return true;
}

const std::vector<Vote>& VotingSystem::getVotes() const {
    return votes_;
}

FraudEngine* VotingSystem::getFraudEngine() {
    return fraudEngine_.get();
}

const FraudEngine* VotingSystem::getFraudEngine() const {
    return fraudEngine_.get();
}

