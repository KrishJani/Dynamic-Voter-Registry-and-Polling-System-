# Dynamic Voter Registry And Polling System

High-performance in-memory voter registry with O(1) operations and concurrent polling simulation.

## Features
- Hash-indexed doubly linked lists for O(1) lookups
- Multi-threaded concurrent processing
- Binary serialization for fast I/O
- Performance benchmarking with 1M+ ops/sec

## Build & Run
```bash
g++ -std=c++17 -O3 -pthread main.cpp -o voter_registry
./voter_registry
