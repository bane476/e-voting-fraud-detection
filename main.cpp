#include <iostream>
#include <vector>
#include <chrono>

#include "core/VotingSystem.h"
#include "core/FraudEngine.h"
#include "simulation/VoteGenerator.h"

int main() {
    using clock = std::chrono::high_resolution_clock;

    std::cout << "Academic E-Voting Fraud Detection System" << std::endl;
    std::cout << "----------------------------------------" << std::endl;

    // PHASE 3 — SIMULATION ENGINE
    VoteGenerator generator;

    // Generate 10,000 voters.
    const std::size_t voterCount = 10'000;
    auto voters = generator.generateVoters(voterCount);

    // Generate votes with injected fraud patterns.
    auto votes = generator.generateVotesWithFraud(voters);

    VotingSystem system;

    // Register all voters with the system.
    for (const auto& v : voters) {
        system.registerVoter(v);
    }

    // Measure time to process all vote events (10k+ with fraud).
    auto tStartProcess = clock::now();

    std::size_t accepted = 0;
    for (const auto& vote : votes) {
        if (system.castVote(vote)) {
            ++accepted;
        }
    }

    auto tEndProcess = clock::now();
    std::chrono::duration<double, std::milli> processMs = tEndProcess - tStartProcess;

    // Run and time graph-based analysis on the voter relationships.
    FraudEngine* engine = system.getFraudEngine();
    auto tStartGraph = clock::now();
    if (engine) {
        engine->analyzeGraph(voters);
    }
    auto tEndGraph = clock::now();
    std::chrono::duration<double, std::milli> graphMs = tEndGraph - tStartGraph;

    // Rough memory-usage estimate for main data structures.
    std::size_t voterMemBytes = voters.size() * sizeof(Voter);
    std::size_t voteEventMemBytes = votes.size() * sizeof(Vote);

    // Summary output.
    const auto& storedVotes = system.getVotes();
    std::cout << "\nSimulation summary:\n";
    std::cout << "Total voters:          " << voters.size() << '\n';
    std::cout << "Total vote events:     " << votes.size() << " (attempted)\n";
    std::cout << "Accepted votes:        " << accepted << '\n';
    std::cout << "Stored votes:          " << storedVotes.size() << '\n';
    std::cout << "Time to process votes: " << processMs.count() << " ms\n";
    std::cout << "Time for graph pass:   " << graphMs.count() << " ms\n";
    std::cout << "Voter array memory:    " << voterMemBytes / 1024.0 << " KB (approx)\n";
    std::cout << "Vote array memory:     " << voteEventMemBytes / 1024.0 << " KB (approx)\n";

    bool fraudDetected = false;
    if (engine) {
        for (const auto& [id, score] : engine->suspicionScore()) {
            if (score > 0) {
                fraudDetected = true;
                break;
            }
        }
    }

    std::cout << "Fraud detected:        " << (fraudDetected ? "YES" : "NO") << '\n';

    // Print top suspicious voters.
    if (engine) {
        const int k = 10;
        auto top = engine->getTopSuspicious(k);

        std::cout << "\nTop " << k << " suspicious voters:\n";
        for (const auto& [voterID, score] : top) {
            std::cout << "  " << voterID << " -> suspicion score = " << score << '\n';
        }
    }

    return 0;
}

