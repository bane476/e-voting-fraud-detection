#include "GraphAnalyzer.h"
#include "VotingSystem.h" // for Voter

#include <algorithm>
#include <numeric>
#include <unordered_map>

namespace {

class DisjointSetUnion {
public:
    explicit DisjointSetUnion(int size) : parent_(size), rank_(size, 0) {
        std::iota(parent_.begin(), parent_.end(), 0);
    }

    int find(int x) {
        if (parent_[x] != x) {
            parent_[x] = find(parent_[x]);
        }
        return parent_[x];
    }

    void unite(int a, int b) {
        a = find(a);
        b = find(b);
        if (a == b) {
            return;
        }
        if (rank_[a] < rank_[b]) {
            std::swap(a, b);
        }
        parent_[b] = a;
        if (rank_[a] == rank_[b]) {
            ++rank_[a];
        }
    }

private:
    std::vector<int> parent_;
    std::vector<int> rank_;
};

struct ResourceStats {
    int sharedGroups{};
    int largestGroup{};
};

} // namespace

void GraphAnalyzer::buildGraph(const std::vector<Voter>& voters) {
    voterIDs_.clear();
    ipGroups_.clear();
    deviceGroups_.clear();

    voterIDs_.reserve(voters.size());
    for (int i = 0; i < static_cast<int>(voters.size()); ++i) {
        voterIDs_.push_back(voters[i].voterID);
        ipGroups_[voters[i].ipAddress].push_back(i);
        deviceGroups_[voters[i].deviceID].push_back(i);
    }
}

std::vector<GraphComponent> GraphAnalyzer::analyzeComponents() const {
    DisjointSetUnion dsu(static_cast<int>(voterIDs_.size()));

    auto unionResourceGroup = [&dsu](const auto& groups) {
        for (const auto& [_, indices] : groups) {
            if (indices.size() < 2) {
                continue;
            }
            const int leader = indices.front();
            for (std::size_t i = 1; i < indices.size(); ++i) {
                dsu.unite(leader, indices[i]);
            }
        }
    };

    unionResourceGroup(ipGroups_);
    unionResourceGroup(deviceGroups_);

    std::unordered_map<int, GraphComponent> byRoot;
    for (int i = 0; i < static_cast<int>(voterIDs_.size()); ++i) {
        byRoot[dsu.find(i)].voterIDs.push_back(voterIDs_[i]);
    }

    std::unordered_map<int, ResourceStats> ipStats;
    for (const auto& [_, indices] : ipGroups_) {
        if (indices.size() < 2) {
            continue;
        }
        auto& stats = ipStats[dsu.find(indices.front())];
        ++stats.sharedGroups;
        stats.largestGroup = std::max(stats.largestGroup, static_cast<int>(indices.size()));
    }

    std::unordered_map<int, ResourceStats> deviceStats;
    for (const auto& [_, indices] : deviceGroups_) {
        if (indices.size() < 2) {
            continue;
        }
        auto& stats = deviceStats[dsu.find(indices.front())];
        ++stats.sharedGroups;
        stats.largestGroup = std::max(stats.largestGroup, static_cast<int>(indices.size()));
    }

    std::vector<GraphComponent> components;
    components.reserve(byRoot.size());
    for (auto& [root, component] : byRoot) {
        const auto ipIt = ipStats.find(root);
        if (ipIt != ipStats.end()) {
            component.sharedIpGroups = ipIt->second.sharedGroups;
            component.largestSharedIpGroup = ipIt->second.largestGroup;
        }

        const auto deviceIt = deviceStats.find(root);
        if (deviceIt != deviceStats.end()) {
            component.sharedDeviceGroups = deviceIt->second.sharedGroups;
            component.largestSharedDeviceGroup = deviceIt->second.largestGroup;
        }

        components.push_back(std::move(component));
    }

    return components;
}
