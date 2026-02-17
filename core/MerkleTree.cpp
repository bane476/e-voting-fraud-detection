#include "MerkleTree.h"
#include "VotingSystem.h" // for Vote

#include <functional>

namespace {

// Simple helper to convert a size_t hash value to a hex string.
std::string toHex(std::size_t value) {
    static const char* digits = "0123456789abcdef";
    std::string result;
    for (int i = (int)(sizeof(std::size_t) * 2) - 1; i >= 0; --i) {
        result.push_back(digits[(value >> (i * 4)) & 0xF]);
    }
    return result;
}

// Hash a textual representation into a hex string.
std::string hashString(const std::string& input) {
    std::hash<std::string> hasher;
    return toHex(hasher(input));
}

} // namespace

// Build a Merkle tree from the provided votes.
// Any modification to a vote should change the resulting root hash.
std::string MerkleTree::buildTree(const std::vector<Vote>& votes) {
    // Step 1: hash each vote into a leaf.
    std::vector<std::string> level;
    level.reserve(votes.size());

    for (const auto& v : votes) {
        std::string leafData = v.voterID + "|" + v.candidateID + "|" + std::to_string(v.timestamp);
        level.push_back(hashString(leafData));
    }

    if (level.empty()) {
        rootHash_.clear();
        return rootHash_;
    }

    // Step 2: iteratively hash pairs of nodes until a single root remains.
    while (level.size() > 1U) {
        if (level.size() % 2U == 1U) {
            // If odd number of nodes, duplicate the last one.
            level.push_back(level.back());
        }

        std::vector<std::string> nextLevel;
        nextLevel.reserve(level.size() / 2U);

        for (std::size_t i = 0; i < level.size(); i += 2U) {
            const std::string& left = level[i];
            const std::string& right = level[i + 1];
            nextLevel.push_back(hashString(left + right));
        }

        level.swap(nextLevel);
    }

    rootHash_ = level.front();
    return rootHash_;
}

std::string MerkleTree::rootHash() const {
    return rootHash_;
}

