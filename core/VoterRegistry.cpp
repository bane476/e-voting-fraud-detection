#include "VoterRegistry.h"

void VoterRegistry::addVoter(const RegisteredVoter& voter) {
    registry_[voter.voterID] = voter;
}

bool VoterRegistry::isRegistered(const std::string& voterID) const {
    return registry_.find(voterID) != registry_.end();
}

bool VoterRegistry::isEligible(const std::string& voterID) const {
    auto it = registry_.find(voterID);
    if (it == registry_.end()) {
        return false;
    }

    const RegisteredVoter& rv = it->second;
    if (rv.age < 18) {
        return false;
    }

    if (rv.hasVoted) {
        return false;
    }

    return true;
}

void VoterRegistry::markVoted(const std::string& voterID) {
    auto it = registry_.find(voterID);
    if (it != registry_.end()) {
        it->second.hasVoted = true;
    }
}

int VoterRegistry::totalRegistered() const {
    return static_cast<int>(registry_.size());
}

const RegisteredVoter* VoterRegistry::find(const std::string& voterID) const {
    auto it = registry_.find(voterID);
    if (it == registry_.end()) {
        return nullptr;
    }
    return &it->second;
}

