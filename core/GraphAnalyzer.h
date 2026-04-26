#ifndef GRAPH_ANALYZER_H
#define GRAPH_ANALYZER_H

#include <string>
#include <unordered_map>
#include <vector>

struct Voter;

struct GraphComponent {
    std::vector<std::string> voterIDs;
    int sharedIpGroups{};
    int sharedDeviceGroups{};
    int largestSharedIpGroup{};
    int largestSharedDeviceGroup{};
};

// Uses DSU-style grouping to detect suspicious relationships between voters
// sharing the same IP address or device ID.
class GraphAnalyzer {
public:
    GraphAnalyzer() = default;
    ~GraphAnalyzer() = default;

    // Build the resource groups used for component analysis.
    void buildGraph(const std::vector<Voter>& voters);

    // Materialize connected components and their shared-resource metadata.
    std::vector<GraphComponent> analyzeComponents() const;

private:
    std::vector<std::string> voterIDs_;
    std::unordered_map<std::string, std::vector<int>> ipGroups_;
    std::unordered_map<std::string, std::vector<int>> deviceGroups_;
};

#endif // GRAPH_ANALYZER_H
