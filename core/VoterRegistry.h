#ifndef VOTER_REGISTRY_H
#define VOTER_REGISTRY_H

#include <string>
#include <unordered_map>

// Official registry entry for a voter in the election.
struct RegisteredVoter {
    std::string voterID;
    std::string name;
    int age{};
    std::string constituency;
    bool hasVoted{false};
};

// Manages the official voter registry and eligibility checks.
class VoterRegistry {
public:
    // Add or update a voter in the registry.
    void addVoter(const RegisteredVoter& voter);

    // Returns true if the voterID exists in the registry.
    bool isRegistered(const std::string& voterID) const;

    // Returns true if the voter exists, is at least 18, and has not voted yet.
    bool isEligible(const std::string& voterID) const;

    // Mark the given voter as having voted, if present.
    void markVoted(const std::string& voterID);

    // Total number of registered voters.
    int totalRegistered() const;

    // Optional helper: get read-only access to a registered voter.
    // Returns nullptr if the voterID is not found.
    const RegisteredVoter* find(const std::string& voterID) const;

private:
    std::unordered_map<std::string, RegisteredVoter> registry_;
};

#endif // VOTER_REGISTRY_H

