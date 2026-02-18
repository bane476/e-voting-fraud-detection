# E-Voting Fraud Detection System

A comprehensive C++ and Python project that simulates an electronic voting environment and provides multiple layers of fraud detection and visualization.

## 🚀 Overview

This system combines a high-performance C++ backend for processing millions of vote events with a modern Flask web dashboard for real-time analysis and visualization. It focuses on **Data Structures & Algorithms** to identify sophisticated fraud patterns like bot-nets, vote spikes, and statistical anomalies.

---

## 🛠 Project Structure

- **`core/`**: C++ Fraud detection engine (Duplicates, Spikes, Graph-based clusters, Merkle Trees).
- **`simulation/`**: Synthetic data generator with realistic turnout and time-of-day modeling.
- **`web_dashboard/`**: Flask-based visualization suite (Charts, Timelines, Impact Analysis).
- **`cpp_engine/`**: Storage for exported simulation results (JSON).

---

## ✨ Key Features

### 1. Advanced Simulation Engine
- **Time-of-Day Curve**: Models voter arrival patterns (8 AM - 8 PM) with peaks and troughs.
- **Turnout Modeling**: Simulates realistic participation rates (e.g., 67%) to detect statistical turnout anomalies.
- **Fraud Injection**: Injects duplicate votes, bot-net clusters sharing IPs/Devices, and high-frequency spikes.

### 2. Multi-Layer Fraud Detection
- **Duplicate Detection**: Uses `unordered_set` for O(1) double-voting checks.
- **Sliding Window Spike Detection**: Identifies abnormal vote surges using queue-based windowing.
- **Graph-Based Bot Detection**: Uses BFS to find connected components in the IP/Device relationship graph.
- **Sensitivity Analysis**: Allows testing results against multiple suspicion thresholds (30, 50, 80).

### 3. Web Dashboard (Flask + Chart.js)
- **Results Visualization**: Side-by-side comparison of Raw vs. Cleaned election results.
- **Vote Timeline**: Interactive line graph showing votes per minute with flagged anomalies.
- **Fraud Impact Panel**: Real-time analysis of removed votes, margin of victory, and outcome stability.
- **Cluster Summary**: High-level textual summary of detected bot-net groups.

---

## 🚦 Getting Started

### 1. Build & Run C++ Engine
Ensure you have a C++17 compiler and CMake installed.

```powershell
# Create build directory
mkdir build
cd build

# Configure and Build
cmake .. -G "MinGW Makefiles"
cmake --build .

# Run Simulation (from project root to ensure correct paths)
cd ..
.\build\e_voting_fraud.exe
```

### 2. Run Web Dashboard
Requires Python 3.8+ and Flask.

```powershell
# Install dependencies
pip install flask

# Run Dashboard
cd web_dashboard
python app.py
```
Visit `http://127.0.0.1:5000` in your browser.

---

## 📊 Algorithmic Complexity

- **Duplicate Detection**: $O(1)$ average per vote.
- **Spike Detection**: Amortized $O(1)$ per vote.
- **Graph Analysis**: $O(V + E)$ for cluster identification.
- **Result Cleaning**: $O(N)$ where $N$ is the number of accepted votes.

---

## 📜 License
Academic project focused on research and educational purposes.
