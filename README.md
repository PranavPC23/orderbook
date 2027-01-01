# orderbook

A limit order book with a matching engine, written in modern C++ (learning project). Prices are in cents.

## Features

- Limit orders, matched by price-time priority
- Partial fills: whatever is left rests in the book
- Cancel a resting order by ID
- Best bid/ask in O(1)
- Replay of orders from a file
- Latency benchmarks (p50/p99)


## Planned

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

## Benchmark

Measures throughput (best of 10 runs) and the latency of every add and cancel, and checks that each run gives the same result as `replay`. To generate a large random file and run the benchmark, from the repository root:

```bash
python3 tools/generate_orders.py --events 1000000 --seed 1 --out /tmp/orders_1m.txt
cmake -S . -B build-release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-release --target order_book_bench
./build-release/bench/order_book_bench /tmp/orders_1m.txt
```

Baseline on an Apple M5 (Ubuntu 24.04 ARM64 VM, GCC): 51.5 ns/event, 19.4 M events/s.

| Latency (ns) | p50 | p99 | p99.9 | max |
|---|---|---|---|---|
| add | 42 | 167 | 209 | 176958 |
| cancel | 42 | 84 | 84 | 6542 |

The clock moves in steps of about 42 ns, so use ns/event to compare two versions.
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