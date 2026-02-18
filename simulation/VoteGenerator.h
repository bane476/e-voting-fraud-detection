#ifndef VOTE_GENERATOR_H
#define VOTE_GENERATOR_H

#include <vector>

struct Voter;
struct Vote;

// Responsible for generating synthetic voters and votes for simulation.
class VoteGenerator {
public:
    VoteGenerator() = default;
    ~VoteGenerator() = default;

    // Generate a population of voters.
    std::vector<Voter> generateVoters(std::size_t count);

    // Generate votes with deliberate fraud injected:
    // - duplicate votes
    // - clusters of voters sharing IPs/devices
    // - spikes of votes in the same time window
    std::vector<Vote> generateVotesWithFraud(const std::vector<Voter>& voters, double turnoutRate = 0.67);
};

#endif // VOTE_GENERATOR_H

