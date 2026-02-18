cmake_minimum_required(VERSION 3.15)

project(EVotingFraudDetection
    VERSION 0.1.0
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(e_voting_fraud
    main.cpp
    core/VotingSystem.cpp
    core/FraudEngine.cpp
    core/GraphAnalyzer.cpp
    core/MerkleTree.cpp
    core/VoterRegistry.cpp
    core/ResultGenerator.cpp
    simulation/VoteGenerator.cpp
)

target_include_directories(e_voting_fraud
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/core
        ${CMAKE_CURRENT_SOURCE_DIR}/simulation
)

