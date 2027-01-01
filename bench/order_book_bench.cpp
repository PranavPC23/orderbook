#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <format>
#include <fstream>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

#include "latency_stats.h"
#include "orderbook/order.h"
#include "orderbook/order_book.h"
#include "orderbook/replay.h"
#include "orderbook/trade.h"

namespace {

using Clock = std::chrono::steady_clock;

constexpr int kRuns = 10;
constexpr std::size_t kClockSamples = 100'000;

std::vector<orderbook::Event> load_events(std::istream& in) {
    std::vector<orderbook::Event> events;
    std::string line;
    while (std::getline(in, line)) events.push_back(orderbook::parse_line(line));
    return events;
}

// Feeds one event to the book and adds the result to the summary. No copies of
// the event, because this is what gets timed. That is why references are passed.
void apply_event(const orderbook::Event& event, orderbook::OrderBook& book,
                 orderbook::ReplaySummary& summary) {
    summary.events++;
    if (const auto* new_order = std::get_if<orderbook::NewLimitOrder>(&event)) {
        const std::vector<orderbook::Trade> trades = book.add(orderbook::Order{
            new_order->id, new_order->side, new_order->price, new_order->quantity});
        summary.trades += trades.size();
        for (const orderbook::Trade& trade : trades) summary.traded_quantity += trade.quantity;
    } else {
        const auto cancel_qty = book.cancel(std::get<orderbook::CancelOrder>(event).id);
        if (cancel_qty == std::nullopt) summary.cancels_not_found++;
    }
}

struct ThroughputResult {
    std::int64_t ns{};
    orderbook::ReplaySummary summary{};
};

struct LatencyResult {
    orderbook::ReplaySummary summary{};
    std::vector<std::int64_t> add_times{};
    std::vector<std::int64_t> cancel_times{};
};

// Feeds all events to a fresh book. Only two clock reads, so the clock adds
// practically nothing to the time per event.
ThroughputResult run_throughput(const std::vector<orderbook::Event>& events) {
    orderbook::OrderBook book;
    ThroughputResult result;
    const auto start = Clock::now();
    for (const orderbook::Event& event : events) apply_event(event, book, result.summary);
    const auto elapsed = Clock::now() - start;
    result.ns = std::chrono::duration_cast<std::chrono::nanoseconds>(elapsed).count();

    result.summary.resting_orders = book.size();
    result.summary.best_bid = book.best_bid();
    result.summary.best_ask = book.best_ask();
    return result;
}

// Feeds all events to a fresh book with a clock read before and after each one,
// so every sample includes the cost of reading the clock. Returns sorted samples.
LatencyResult run_latency(const std::vector<orderbook::Event>& events) {
    orderbook::OrderBook book;
    LatencyResult result;
    result.add_times.reserve(events.size());
    result.cancel_times.reserve(events.size());
    for (const orderbook::Event& event : events) {
        const auto start = Clock::now();
        apply_event(event, book, result.summary);
        const auto elapsed = Clock::now() - start;
        std::int64_t duration_ns =
            std::chrono::duration_cast<std::chrono::nanoseconds>(elapsed).count();
        if (std::holds_alternative<orderbook::NewLimitOrder>(event))
            result.add_times.push_back(duration_ns);
        else
            result.cancel_times.push_back(duration_ns);
    }
    std::sort(result.add_times.begin(), result.add_times.end());
    std::sort(result.cancel_times.begin(), result.cancel_times.end());

    result.summary.resting_orders = book.size();
    result.summary.best_bid = book.best_bid();
    result.summary.best_ask = book.best_ask();
    return result;
}

void print_throughput(const std::string& name, std::int64_t ns, std::size_t events) {
    const double ns_per_event = static_cast<double>(ns) / static_cast<double>(events);
    std::cout << std::format("{:<6} {:>8.1f} ns/event {:>8.2f} M events/s\n", name, ns_per_event,
                             1000.0 / ns_per_event);
}

// `sorted` must be in ascending order, as percentile() requires.
void print_latency(const std::string& name, const std::vector<std::int64_t>& sorted) {
    if (sorted.empty()) {
        std::cout << std::format("{:<8} no samples\n", name);
        return;
    }
    std::cout << std::format("{:<8} {:>8} {:>8} {:>8} {:>8} {:>10}\n", name, sorted.size(),
                             orderbook::bench::percentile(500, sorted),
                             orderbook::bench::percentile(990, sorted),
                             orderbook::bench::percentile(999, sorted), sorted.back());
}

void print_summary(const orderbook::ReplaySummary& summary) {
    std::cout << std::format("trades            {:>10}\n", summary.trades)
              << std::format("traded quantity   {:>10}\n", summary.traded_quantity)
              << std::format("cancels not found {:>10}\n", summary.cancels_not_found)
              << std::format("resting orders    {:>10}\n", summary.resting_orders);
}

// The clock moves in steps, and reading it takes time. Both limit what a single
// latency sample can tell us.
void print_clock() {
    std::vector<std::int64_t> times;
    times.reserve(kClockSamples);
    for (std::size_t i = 0; i < kClockSamples; ++i) {
        const auto start = Clock::now();
        const auto elapsed = Clock::now() - start;
        times.push_back(std::chrono::duration_cast<std::chrono::nanoseconds>(elapsed).count());
    }
    std::sort(times.begin(), times.end());

    const auto step = std::upper_bound(times.begin(), times.end(), 0);  // first one above 0
    std::cout << std::format("Clock: step {} ns, empty measurement {} ns (median)\n\n",
                             step == times.end() ? 0 : *step,
                             orderbook::bench::percentile(500, times));
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "USAGE: ./order_book_bench <filename>" << '\n';
        return 1;
    }
    std::ifstream file(argv[1]);
    if (!file) {
        std::cerr << "Could not open the file to replay: " << argv[1] << '\n';
        return 1;
    }
#ifndef NDEBUG
    std::cout << "WARNING: not a Release build, the times mean nothing\n\n";
#endif
    try {
        const std::vector<orderbook::Event> events = load_events(file);
        if (events.empty()) throw std::runtime_error("the file has no events");

        print_clock();

        // The same file through replay(): what every run below has to reproduce.
        file.clear();  // getline left the stream at the end of the file
        file.seekg(0);
        const orderbook::ReplaySummary expected = orderbook::replay(file);

        std::cout << std::format("Throughput, {} events\n", events.size());
        std::int64_t best = 0;
        for (int run = 1; run <= kRuns; ++run) {
            const ThroughputResult result = run_throughput(events);
            if (result.summary != expected)
                throw std::runtime_error(std::format("run {} doesn't match replay", run));
            print_throughput(std::format("run {}", run), result.ns, events.size());
            best = run == 1 ? result.ns : std::min(best, result.ns);
        }
        print_throughput("best", best, events.size());

        const LatencyResult latency = run_latency(events);
        if (latency.summary != expected)
            throw std::runtime_error("the latency run doesn't match replay");
        std::cout << std::format(
            "\nLatency in ns, one clock read before and after every event\n"
            "{:<8} {:>8} {:>8} {:>8} {:>8} {:>10}\n",
            "", "samples", "p50", "p99", "p99.9", "max");
        print_latency("add", latency.add_times);
        print_latency("cancel", latency.cancel_times);

        std::cout << "\nEvery run matches replay:\n";
        print_summary(expected);
    } catch (const std::exception& e) {
        std::cerr << "order_book_bench: " << e.what() << '\n';
        return 1;
    }
}