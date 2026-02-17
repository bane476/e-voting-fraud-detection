## E-Voting Fraud Detection System (Academic Project)

This is a console-based C++ project that simulates an electronic voting environment and provides academic-level fraud detection mechanisms focused on **data structures and algorithms**.

### Project Structure

- `core/`
  - `VotingSystem.h`, `VotingSystem.cpp`
  - `FraudEngine.h`, `FraudEngine.cpp`
  - `GraphAnalyzer.h`, `GraphAnalyzer.cpp`
  - `MerkleTree.h`, `MerkleTree.cpp`
- `simulation/`
  - `VoteGenerator.h`, `VoteGenerator.cpp`
- `main.cpp`

All **fraud detection and analysis logic** must stay inside `core/`.  
All **simulation and synthetic data generation** must stay inside `simulation/`.

### Build (CMake)

This project uses a minimal CMake setup:

1. Create a build directory:
   ```bash
   mkdir build
   cd build
   ```
2. Configure and build:
   ```bash
   cmake ..
   cmake --build .
   ```
3. Run the executable (name may vary by generator, e.g. `e_voting_fraud` or `Debug/e_voting_fraud.exe` on Windows).

### Notes

- The focus is on **clarity of algorithms and data structures**, not production-level robustness.
- Implementation will be added **step-by-step**; current scaffolding only defines the required modular structure.

### Performance & Complexity (Phase 4)

- **Duplicate detection**: uses an `unordered_set<std::string>` to track seen voter IDs.  
  - **Time complexity**: average-case \(O(1)\) per vote.
- **Spike detection**: maintains a sliding window of recent vote timestamps in a `queue`.  
  - **Time complexity**: amortised \(O(1)\) per vote, \(O(n)\) over \(n\) votes.
- **Graph traversal (bot clusters)**: uses adjacency lists and BFS over voters and their shared IP/device connections.  
  - **Time complexity**: \(O(V + E)\), where \(V\) is number of voters and \(E\) is number of edges between them.


