#ifndef GRAPH_ANALYZER_H
#define GRAPH_ANALYZER_H

#include <unordered_map>
#include <vector>
#include <string>

struct Voter;

// Uses graph-based algorithms to detect suspicious relationships between voters
// sharing the same IP address or device ID.
class GraphAnalyzer {
public:
    GraphAnalyzer() = default;
    ~GraphAnalyzer() = default;

    // 🕸 FEATURE 3 — Graph-Based Bot Detection
    // Build an adjacency list connecting voters that share IP or deviceID.
    void buildGraph(const std::vector<Voter>& voters);

    // Find connected components (clusters) of linked voters.
    // Each component is a vector of voterIDs.
    std::vector<std::vector<std::string>> findConnectedComponents() const;

private:
    // adjacencyList_[voterID] = list of neighboring voterIDs.
    std::unordered_map<std::string, std::vector<std::string>> adjacencyList_;
};

#endif // GRAPH_ANALYZER_H

