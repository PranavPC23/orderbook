# orderbook

A limit order book with a matching engine, written in modern C++ (learning project).

## Features

- Limit orders, matched by price-time priority
- Partial fills: whatever is left rests in the book
- Cancel a resting order by ID
- Best bid/ask in O(1)

## Planned

- Replay of orders from a file
- Latency benchmarks (p50/p99)
- A multi-threaded input pipeline

## Requirements

- A C++20 compiler (GCC 13+ or Clang 18+)
- CMake 3.20+
- Ninja
- GoogleTest

On Ubuntu 24.04:

```bash
sudo apt-get install -y build-essential cmake ninja-build libgtest-dev
```

## Build

From the repository root:

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
```

## Test

```bash
ctest --test-dir build --output-on-failure
```

### With sanitizers (ASan + UBSan)

Builds into a separate folder and runs the tests with AddressSanitizer and UndefinedBehaviorSanitizer:

```bash
cmake -S . -B build-asan -G Ninja -DCMAKE_BUILD_TYPE=Debug -DENABLE_SANITIZERS=ON
cmake --build build-asan
ctest --test-dir build-asan --output-on-failure
```