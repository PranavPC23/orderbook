# orderbook

A limit order book with a matching engine, written in modern C++ (learning project).

## Planned

- Limit orders, matching by price-time priority, partial fills, cancels
- Replay of orders from a file
- Latency benchmarks (p50/p99)
- A multi-threaded input pipeline

## Build

cd ~/orderbook
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug && cmake --build build && ctest --test-dir build --output-on-failure
cmake -S . -B build-asan -G Ninja -DCMAKE_BUILD_TYPE=Debug -DENABLE_SANITIZERS=ON && cmake --build build-asan && ctest --test-dir build-asan --output-on-failure

## Test

TODO