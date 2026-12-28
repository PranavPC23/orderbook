# orderbook

A limit order book with a matching engine, written in modern C++ (learning project). Prices are in cents.

## Features

- Limit orders, matched by price-time priority
- Partial fills: whatever is left rests in the book
- Cancel a resting order by ID
- Best bid/ask in O(1)
- Replay of orders from a file

## Planned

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

## Replay

Feeds a file of orders and cancels through the book and prints a summary. One event per line:

```
LIMIT <OrderID> <BUY|SELL> <Price> <Quantity>
CANCEL <OrderID>
```

```bash
printf 'LIMIT 1 BUY 100 50\nLIMIT 2 SELL 100 20\nCANCEL 1\n' > orders.txt
./build/replay orders.txt
```

A line that can't be read stops the run with a non-zero exit code. An order the book refuses is counted, and the run carries on.

To generate a large random file (the same seed always gives the same file):

```bash
python3 tools/generate_orders.py --events 1000000 --seed 1 --cancels 0.3 --out /tmp/orders.txt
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