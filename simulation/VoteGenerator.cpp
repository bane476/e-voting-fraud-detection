#include "VoteGenerator.h"
#include "VotingSystem.h"

#include <algorithm>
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
    std::uniform_int_distribution<int> householdSizeDist(1, 4);

    std::size_t i = 0;
    int householdId = 1;
    while (i < count) {
        const int householdSize = householdSizeDist(rng);
        const std::string householdIp =
            "192.168." + std::to_string((householdId / 250) % 250) + "." + std::to_string((householdId % 250) + 1);

        for (int member = 0; member < householdSize && i < count; ++member, ++i) {
            Voter v;
            v.voterID = "V" + std::to_string(i + 1);
            v.deviceID = "DEV" + std::to_string(i + 1);
            v.ipAddress = householdIp;
            v.latitude = randomDouble(rng, -90.0, 90.0);
            v.longitude = randomDouble(rng, -180.0, 180.0);
            v.timestamp = static_cast<long long>(1'700'000'000LL + static_cast<long long>(i));
            voters.push_back(v);
        }

        ++householdId;
    }

    // Inject 200 voters that share the exact same IP to create a suspicious cluster.
    const std::size_t sameIpCount = 200;
    const std::string sharedIp = "10.0.0.42";
    for (std::size_t i = 0; i < sameIpCount && i < voters.size(); ++i) {
        voters[i].ipAddress = sharedIp;
    }

    return voters;
}

std::vector<Vote> VoteGenerator::generateVotesWithFraud(const std::vector<Voter>& voters, double turnoutRate) {
    std::vector<Vote> votes;
    votes.reserve(voters.size() + 50); // base votes + duplicates (fakes added later)

    std::random_device rd;
    std::mt19937 rng(rd());

    // Simple candidate pool.
    const std::vector<std::string> candidates = {"CAND_A", "CAND_B", "CAND_C"};
    std::uniform_int_distribution<int> candDist(0, static_cast<int>(candidates.size() - 1));

    // Base timestamp (8:00 AM on some day).
    const long long baseTime = 1'700'100'000LL;

    // Time-of-day weights (12 hours: 8 AM to 8 PM).
    // 8-10 AM (index 0,1) -> moderate (0.6)
    // 11-2 PM (index 3,4,5,6) -> low (0.2)
    // 3-6 PM  (index 7,8,9,10) -> peak (1.0)
    // Others (index 2, 11) -> 0.4
    std::vector<double> weights = {0.6, 0.6, 0.4, 0.2, 0.2, 0.2, 0.2, 1.0, 1.0, 1.0, 1.0, 0.4};
    std::discrete_distribution<int> hourDist(weights.begin(), weights.end());
    std::uniform_int_distribution<int> secDist(0, 3599);

    // 1. Regular votes based on turnout rate.
    std::uniform_real_distribution<double> turnoutDist(0.0, 1.0);
    for (std::size_t i = 0; i < voters.size(); ++i) {
        if (turnoutDist(rng) > turnoutRate) {
            continue; // Voter did not show up.
        }

        Vote vote;
        vote.voterID = voters[i].voterID;
        vote.candidateID = candidates[candDist(rng)];
        
        // Generate timestamp based on curve.
        int hourOffset = hourDist(rng);
        int secOffset = secDist(rng);
        vote.timestamp = baseTime + (hourOffset * 3600) + secOffset;

        votes.push_back(vote);
    }

    // 2. Inject some artificial spikes specifically to trigger detection.
    // We add 300 extra votes in a very tight 30-second window at 4 PM (hour 8).
    const std::size_t spikeCount = 300;
    const long long spikeStartTime = baseTime + (8 * 3600); // 4 PM
    for (std::size_t i = 0; i < spikeCount; ++i) {
        Vote vote;
        // Pick a random voter from the population (might be a duplicate or new).
        std::uniform_int_distribution<std::size_t> vIdxDist(0, voters.size() - 1);
        vote.voterID = voters[vIdxDist(rng)].voterID;
        vote.candidateID = candidates[candDist(rng)];
        vote.timestamp = spikeStartTime + (i % 30);
        votes.push_back(vote);
    }

    // 3. Inject 50 duplicate votes by re-using existing voterIDs.
    const std::size_t duplicateCount = 50;
    std::uniform_int_distribution<std::size_t> voterIndexDist(0, voters.size() - 1);
    for (std::size_t i = 0; i < duplicateCount; ++i) {
        std::size_t idx = voterIndexDist(rng);

        Vote dup;
        dup.voterID = voters[idx].voterID;
        dup.candidateID = candidates[candDist(rng)];
        dup.timestamp = baseTime + (11 * 3600) + i; // Near the end of day

        votes.push_back(dup);
    }

    // PHASE 6 — HYBRID SIMULATION MODE
    // Inject ~5% fake / unregistered voterIDs to simulate invalid attempts.
    const std::size_t fakeCount = static_cast<std::size_t>(voters.size() * 0.05);
    for (std::size_t i = 0; i < fakeCount; ++i) {
        Vote fake;
        fake.voterID = "FAKE_" + std::to_string(i + 1); // not present in registry
        fake.candidateID = candidates[candDist(rng)];
        fake.timestamp = baseTime + (5 * 3600) + i;
        votes.push_back(fake);
    }

    std::sort(votes.begin(), votes.end(), [](const Vote& a, const Vote& b) {
        if (a.timestamp != b.timestamp) {
            return a.timestamp < b.timestamp;
        }
        if (a.voterID != b.voterID) {
            return a.voterID < b.voterID;
        }
        return a.candidateID < b.candidateID;
    });

    return votes;
}
