#include "VoteGenerator.h"
#include "VotingSystem.h"

#include <random>
#include <string>

// Helper to create a random double in [min, max].
static double randomDouble(std::mt19937& rng, double min, double max) {
    std::uniform_real_distribution<double> dist(min, max);
    return dist(rng);
}

std::vector<Voter> VoteGenerator::generateVoters(std::size_t count) {
    std::vector<Voter> voters;
    voters.reserve(count);

    std::random_device rd;
    std::mt19937 rng(rd());

    for (std::size_t i = 0; i < count; ++i) {
        Voter v;
        v.voterID = "V" + std::to_string(i + 1);
        v.deviceID = "DEV" + std::to_string(i + 1);
        v.ipAddress = "192.168.1." + std::to_string((i % 250) + 1);
        v.latitude = randomDouble(rng, -90.0, 90.0);
        v.longitude = randomDouble(rng, -180.0, 180.0);
        v.timestamp = static_cast<long long>(1'700'000'000LL + static_cast<long long>(i));

        voters.push_back(v);
    }

    // Inject 200 voters that share the exact same IP to create a suspicious cluster.
    const std::size_t sameIpCount = 200;
    const std::string sharedIp = "10.0.0.42";
    for (std::size_t i = 0; i < sameIpCount && i < voters.size(); ++i) {
        voters[i].ipAddress = sharedIp;
    }

    return voters;
}

std::vector<Vote> VoteGenerator::generateVotesWithFraud(const std::vector<Voter>& voters) {
    std::vector<Vote> votes;
    votes.reserve(voters.size() + 50); // base votes + duplicates (fakes added later)

    std::random_device rd;
    std::mt19937 rng(rd());

    // Simple candidate pool.
    const std::vector<std::string> candidates = {"CAND_A", "CAND_B", "CAND_C"};
    std::uniform_int_distribution<int> candDist(0, static_cast<int>(candidates.size() - 1));

    // Base timestamp.
    const long long baseTime = 1'700'100'000LL;

    // Inject 500 votes within the same 60-second window.
    const std::size_t spikeCount = 500;
    for (std::size_t i = 0; i < voters.size(); ++i) {
        Vote vote;
        vote.voterID = voters[i].voterID;
        vote.candidateID = candidates[candDist(rng)];

        if (i < spikeCount) {
            // Place these votes inside [baseTime, baseTime + 59].
            vote.timestamp = baseTime + static_cast<long long>(i % 60);
        } else {
            // Spread remaining votes outside the spike window.
            vote.timestamp = baseTime + 1'000 + static_cast<long long>(i * 10);
        }

        votes.push_back(vote);
    }

    // Inject 50 duplicate votes by re-using existing voterIDs.
    const std::size_t duplicateCount = 50;
    std::uniform_int_distribution<std::size_t> voterIndexDist(0, voters.size() - 1);
    for (std::size_t i = 0; i < duplicateCount; ++i) {
        std::size_t idx = voterIndexDist(rng);

        Vote dup;
        dup.voterID = voters[idx].voterID;
        dup.candidateID = candidates[candDist(rng)];
        dup.timestamp = baseTime + 2'000 + static_cast<long long>(i);

        votes.push_back(dup);
    }

    // PHASE 6 — HYBRID SIMULATION MODE
    // Inject ~5% fake / unregistered voterIDs to simulate invalid attempts.
    const std::size_t fakeCount = static_cast<std::size_t>(voters.size() * 0.05);
    for (std::size_t i = 0; i < fakeCount; ++i) {
        Vote fake;
        fake.voterID = "FAKE_" + std::to_string(i + 1); // not present in registry
        fake.candidateID = candidates[candDist(rng)];
        fake.timestamp = baseTime + 3'000 + static_cast<long long>(i);
        votes.push_back(fake);
    }

    return votes;
}

