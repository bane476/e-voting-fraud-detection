#include "VotingSystem.h"
#include "FraudEngine.h"
#include "VoterRegistry.h"

#include <memory>

VotingSystem::VotingSystem()
    : fraudEngine_(std::make_unique<FraudEngine>()),
      voterRegistry_(std::make_unique<VoterRegistry>()) {
}

VotingSystem::~VotingSystem() = default;

void VotingSystem::registerVoter(const Voter& voter) {
    // Ensure each voterID is tracked; re-registration does not reset status.
    if (hasVoted_.find(voter.voterID) == hasVoted_.end()) {
        hasVoted_[voter.voterID] = false;
    }

    // Also add a corresponding entry in the official registry with
    // a default adult age so simulated voters are eligible by default.
    if (voterRegistry_) {
        RegisteredVoter rv;
        rv.voterID = voter.voterID;
        rv.name = voter.voterID;       // placeholder
        rv.age = 25;                   // default adult age

        // Simple constituency assignment based on voterID to keep things
        // deterministic but non-trivial. This remains purely in-memory.
        char lastChar = !voter.voterID.empty() ? voter.voterID.back() : '0';
        int bucket = (lastChar - '0') % 3;
        if (bucket == 0) {
            rv.constituency = "North";
        } else if (bucket == 1) {
            rv.constituency = "South";
        } else {
            rv.constituency = "East";
        }

        rv.hasVoted = false;
        voterRegistry_->addVoter(rv);
    }
}

bool VotingSystem::castVote(const Vote& vote) {
    // Authentication and eligibility via VoterRegistry first.
    if (!voterRegistry_ || !voterRegistry_->isRegistered(vote.voterID)) {
        ++rejectedUnregistered_;
        return false;
    }

    const RegisteredVoter* rv = voterRegistry_->find(vote.voterID);
    if (!rv) {
        ++rejectedUnregistered_;
        return false;
    }

    if (rv->age < 18) {
        ++rejectedUnderage_;
        return false;
    }

    if (rv->hasVoted) {
        ++rejectedDuplicate_;
        return false;
    }

    // At this point voter is authenticated and eligible.
    auto it = hasVoted_.find(vote.voterID);
    if (it == hasVoted_.end()) {
        // Should not normally happen if registerVoter was used correctly,
        // but treat it as unregistered at the core system level.
        ++rejectedUnregistered_;
        return false;
    }
    if (it->second) {
        // Local duplicate safeguard (should mirror registry's hasVoted).
        ++rejectedDuplicate_;
        return false;
    }

    // Accept vote: record in storage and mark as voted in both layers.
    votes_.push_back(vote);
    it->second = true;
    voterRegistry_->markVoted(vote.voterID);

    // Now notify FraudEngine about this accepted vote.
    if (fraudEngine_) {
        fraudEngine_->checkDuplicate(vote.voterID);
        fraudEngine_->detectSpike(vote.timestamp, vote.voterID);
    }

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

