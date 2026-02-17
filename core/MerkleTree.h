#ifndef MERKLE_TREE_H
#define MERKLE_TREE_H

#include <string>
#include <vector>

struct Vote;

// Merkle tree structure for vote integrity verification.
class MerkleTree {
public:
    MerkleTree() = default;
    ~MerkleTree() = default;

    // 🔐 FEATURE 5 — Merkle Tree (Tamper Detection)
    // Build a Merkle tree from the given list of votes and return the root hash.
    std::string buildTree(const std::vector<Vote>& votes);

    // Access the last computed root hash.
    std::string rootHash() const;

private:
    std::string rootHash_;
};

#endif // MERKLE_TREE_H

