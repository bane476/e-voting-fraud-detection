#include <iostream>
#include <vector>
#include <chrono>
#include <iomanip>

#include "core/VotingSystem.h"
#include "core/FraudEngine.h"
#include "core/VoterRegistry.h"
#include "core/ResultGenerator.h"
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

    // Generate votes with injected fraud patterns and turnout modeling.
    const double expectedTurnoutRate = 0.67;
    auto votes = generator.generateVotesWithFraud(voters, expectedTurnoutRate);

    VotingSystem system;

    // Register all voters with the system.
    for (const auto& v : voters) {
        system.registerVoter(v);
    }

    // Measure time to process all vote events.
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

    const auto& storedVotes = system.getVotes();
    const auto& voteAttempts = system.getVoteAttempts();
    const VoterRegistry* regForMem = system.getVoterRegistry();

    // Final Output per sample
    std::cout << "============================================================" << std::endl;
    std::cout << "        E-VOTING FRAUD DETECTION SYSTEM (ACADEMIC)" << std::endl;
    std::cout << "============================================================" << std::endl;

    std::cout << "\nPopulation & Participation" << std::endl;
    std::cout << "------------------------------------------------------------" << std::endl;
    std::cout << std::left << std::setw(30) << "Registered Population" << ": " << voters.size() << std::endl;
    std::cout << std::left << std::setw(30) << "Vote Attempts" << ": " << votes.size() << std::endl;
    std::cout << std::left << std::setw(30) << "Vote Attempts Logged" << ": " << voteAttempts.size() << std::endl;
    std::cout << std::left << std::setw(30) << "Accepted Votes" << ": " << accepted << std::endl;
    std::cout << std::left << std::setw(30) << "Rejected Votes" << ": " 
              << (system.getRejectedUnregistered() + system.getRejectedUnderage() + system.getRejectedDuplicate()) << std::endl;

    std::cout << "\nRejection Breakdown" << std::endl;
    std::cout << "  - Unregistered              : " << system.getRejectedUnregistered() << std::endl;
    std::cout << "  - Duplicate Attempts        : " << system.getRejectedDuplicate() << std::endl;
    std::cout << "  - Underage                  : " << system.getRejectedUnderage() << std::endl;

    const VoterRegistry* registry = system.getVoterRegistry();
    if (registry && engine) {
        ResultGenerator resultGen;
        for (const auto& v : storedVotes) resultGen.countVote(v);

        resultGen.printTurnoutAnalysis(*registry, expectedTurnoutRate);

        std::cout << "\nFraud Detection Overview" << std::endl;
        std::cout << "------------------------------------------------------------" << std::endl;
        
        // Simple counts for the summary
        int suspiciousCount = 0;
        for (const auto& [id, score] : engine->suspicionScore()) {
            if (score > 50) suspiciousCount++;
        }
        const auto topSuspicious = engine->getTopSuspiciousDetailed(10);

        std::cout << std::left << std::setw(30) << "Duplicate Events Detected" << ": " << system.getRejectedDuplicate() << std::endl;
        std::cout << std::left << std::setw(30) << "Spike Windows Triggered" << ": " << engine->spikeWindowsTriggered() << std::endl;
        std::cout << std::left << std::setw(30) << "Bot Clusters Identified" << ": " << engine->suspiciousClusters() << std::endl;
        std::cout << std::left << std::setw(30) << "Suspicious Voters Flagged" << ": " << suspiciousCount << std::endl;

        std::cout << "\nFraud Presence                : " << (suspiciousCount > 0 ? "YES" : "NO") << std::endl;

        std::cout << "\nPerformance Metrics" << std::endl;
        std::cout << "------------------------------------------------------------" << std::endl;
        std::cout << std::left << std::setw(30) << "Vote Processing Time" << ": " << std::fixed << std::setprecision(2) << processMs.count() / 1000.0 << " s" << std::endl;
        std::cout << std::left << std::setw(30) << "Graph Analysis Time" << ": " << graphMs.count() / 1000.0 << " s" << std::endl;

        std::cout << "\nMemory Usage (Approx.)" << std::endl;
        std::cout << std::left << std::setw(14) << "  Voter Data" << ": " << std::fixed << std::setprecision(2) << (voterMemBytes / (1024.0 * 1024.0)) << " MB" << std::endl;
        std::cout << std::left << std::setw(14) << "  Vote Data" << ": " << (voteEventMemBytes / (1024.0 * 1024.0)) << " MB" << std::endl;
        
        double registryMem = regForMem ? (regForMem->totalRegistered() * sizeof(RegisteredVoter) / (1024.0 * 1024.0)) : 0;
        std::cout << std::left << std::setw(14) << "  Registry Layer" << ": " << registryMem << " MB" << std::endl;

        std::cout << "\n============================================================" << std::endl;
        std::cout << "ELECTION RESULTS" << std::endl;
        std::cout << "============================================================" << std::endl;

        // PHASE 5 — SENSITIVITY ANALYSIS (Academic Gold)
        std::cout << "\nSensitivity Analysis (Threshold Impact)" << std::endl;
        std::cout << "------------------------------------------------------------" << std::endl;
        std::cout << std::left << std::setw(15) << "Threshold" 
                  << std::setw(20) << "Votes Removed" 
                  << std::setw(20) << "Cleaned Winner" << std::endl;
        
        for (int t : {30, 50, 80}) {
            resultGen.removeSuspiciousVotes(engine->suspicionScore(), t, *registry);
            int removed = 0;
            // Calculate removed count
            int rawTotal = 0;
            for (const auto& [_, c] : resultGen.getRawCandidateCounts()) rawTotal += c;
            int cleanedTotal = 0;
            for (const auto& [_, c] : resultGen.getCleanedCandidateCounts()) cleanedTotal += c;
            removed = rawTotal - cleanedTotal;

            std::cout << std::left << std::setw(15) << t 
                      << std::setw(20) << removed 
                      << std::setw(20) << resultGen.getCleanedWinner() << std::endl;
        }

        // Final selection for detailed printing
        resultGen.removeSuspiciousVotes(engine->suspicionScore(), 50, *registry);
        resultGen.printRawResults();
        resultGen.printCleanedResults();
        resultGen.printFraudImpactReport();
        resultGen.printConstituencyWinners();

        std::cout << "\nTop Suspicious Voters" << std::endl;
        std::cout << "------------------------------------------------------------" << std::endl;
        for (const auto& voter : topSuspicious) {
            std::cout << voter.voterID << " (score " << voter.score << ")";
            if (!voter.reasons.empty()) {
                std::cout << " : ";
                for (std::size_t i = 0; i < voter.reasons.size(); ++i) {
                    if (i > 0) {
                        std::cout << ", ";
                    }
                    std::cout << voter.reasons[i];
                }
            }
            std::cout << std::endl;
        }

        std::cout << "\n============================================================" << std::endl;
        std::cout << "SYSTEM STATUS: " << (suspiciousCount > 0 ? "FRAUD DETECTED – RESULTS REQUIRE REVIEW" : "SECURE") << std::endl;
        std::cout << "============================================================" << std::endl;

        // Export to JSON
        int totalVotes = static_cast<int>(votes.size());
        double actualTurnoutPercent = (voters.size() > 0) ? (static_cast<double>(accepted) / voters.size() * 100.0) : 0.0;
        
        // Calculate per-minute timeline
        std::unordered_map<long long, int> perMinuteVotes;
        long long minTimestamp = -1;
        for (const auto& v : storedVotes) {
            long long minute = v.timestamp / 60;
            perMinuteVotes[minute]++;
            if (minTimestamp == -1 || v.timestamp < minTimestamp) minTimestamp = v.timestamp;
        }
        
        // Normalize minute keys to be relative to the start of the simulation
        std::unordered_map<long long, int> normalizedTimeline;
        long long startMinute = (minTimestamp != -1) ? (minTimestamp / 60) : 0;
        for (const auto& [min, count] : perMinuteVotes) {
            normalizedTimeline[min - startMinute] = count;
        }

        resultGen.toJSON("cpp_engine/output.json",
                         (int)voters.size(),
                         totalVotes,
                         (int)voteAttempts.size(),
                         (int)accepted,
                         system.getRejectedUnregistered(),
                         system.getRejectedDuplicate(),
                         system.getRejectedUnderage(),
                         actualTurnoutPercent,
                         suspiciousCount > 0,
                         suspiciousCount,
                         engine->spikeWindowsTriggered(),
                         processMs.count() / 1000.0,
                         graphMs.count() / 1000.0,
                         voterMemBytes / (1024.0 * 1024.0),
                         voteEventMemBytes / (1024.0 * 1024.0),
                         registryMem,
                         normalizedTimeline,
                         engine->totalClusters(),
                         engine->largestClusterSize(),
                         engine->suspiciousClusters(),
                         topSuspicious);
    }

    return 0;
}
