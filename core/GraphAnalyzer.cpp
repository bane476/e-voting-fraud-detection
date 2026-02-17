#include "GraphAnalyzer.h"
#include "VotingSystem.h" // for Voter

#include <unordered_set>
#include <queue>

// Build graph where vertices are voterIDs and edges connect voters
// that share either the same IP or the same deviceID.
void GraphAnalyzer::buildGraph(const std::vector<Voter>& voters) {
    adjacencyList_.clear();

    // Maps from IP / deviceID to the list of voterIDs using them.
    std::unordered_map<std::string, std::vector<std::string>> ipToVoters;
    std::unordered_map<std::string, std::vector<std::string>> deviceToVoters;

    for (const auto& v : voters) {
        ipToVoters[v.ipAddress].push_back(v.voterID);
        deviceToVoters[v.deviceID].push_back(v.voterID);
        // Ensure each voter appears in adjacency even if isolated.
        adjacencyList_[v.voterID];
    }

    auto linkVoters = [this](const std::vector<std::string>& group) {
        const std::size_t n = group.size();
        for (std::size_t i = 0; i < n; ++i) {
            for (std::size_t j = i + 1; j < n; ++j) {
                const std::string& a = group[i];
                const std::string& b = group[j];
                adjacencyList_[a].push_back(b);
                adjacencyList_[b].push_back(a);
            }
        }
    };

    // Connect voters sharing the same IP.
    for (const auto& [ip, group] : ipToVoters) {
        if (group.size() > 1) {
            linkVoters(group);
        }
    }

    // Connect voters sharing the same deviceID.
    for (const auto& [device, group] : deviceToVoters) {
        if (group.size() > 1) {
            linkVoters(group);
        }
    }
}

// Standard BFS-based connected-components finder on an undirected graph.
std::vector<std::vector<std::string>> GraphAnalyzer::findConnectedComponents() const {
    std::vector<std::vector<std::string>> components;
    std::unordered_set<std::string> visited;

    for (const auto& [voterID, _] : adjacencyList_) {
        if (visited.count(voterID)) {
            continue;
        }

        std::vector<std::string> component;
        std::queue<std::string> q;

        visited.insert(voterID);
        q.push(voterID);

        while (!q.empty()) {
            std::string current = q.front();
            q.pop();
            component.push_back(current);

            auto it = adjacencyList_.find(current);
            if (it == adjacencyList_.end()) {
                continue;
            }

            for (const auto& neighbor : it->second) {
                if (!visited.count(neighbor)) {
                    visited.insert(neighbor);
                    q.push(neighbor);
                }
            }
        }

        components.push_back(std::move(component));
    }

    return components;
}

