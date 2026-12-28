#pragma once

// Decisions:
// - Format: one event per line, fields separated by one or more spaces:
//     LIMIT <OrderID> <BUY|SELL> <Price> <Quantity>
//     CANCEL <OrderID>
//   Keywords and sides are case-insensitive. Price is in cents (1 = $0.01), so
//   100.50 is malformed.
// - Malformed line (unknown keyword, missing or extra field, bad number): the
//   run terminates, because everything after it depends on a book we can no longer
//   trust. The summary up to that point is still returned, with err set.
// - Refused order (Order or OrderBook throws std::invalid_argument, e.g.
//   quantity 0 or a non-increasing ID): counted in rejected_orders and the run
//   carries on.
// - parse_line returns plain values, not an Order: Order's constructor throws
//   on quantity 0, which would make a refused order look like a malformed line.
// - parse_line throws std::runtime_error, not std::invalid_argument, so replay
//   can tell the two cases apart.
// - Empty lines (or only spaces) are skipped, but still count for the line number in
//   err. parse_line doesn't know the line number; replay adds it.
// - replay takes a std::istream&, so tests can pass a string instead of a file.
#include <cstdint>
#include <istream>
#include <optional>
#include <string>
#include <string_view>
#include <variant>

#include "orderbook/side.h"
#include "orderbook/types.h"

namespace orderbook {

struct NewLimitOrder {
    OrderID id;
    Side side;
    Price price;
    Quantity quantity;
};

struct CancelOrder {
    OrderID id;
};

struct ReplaySummary {
    std::uint64_t events{};  // lines read successfully, including refused orders
    std::uint64_t trades{};
    Quantity traded_quantity{};
    std::uint64_t rejected_orders{};
    std::uint64_t cancels_not_found{};
    std::uint64_t resting_orders{};
    std::optional<Price> best_bid{};
    std::optional<Price> best_ask{};
    std::string err{};  // why the run stopped early; empty = the whole stream was replayed
    bool operator==(const ReplaySummary& other) const = default;
};
using Event = std::variant<NewLimitOrder, CancelOrder>;

// Runs a loop that goes over the istream line by line, calls parse_line and incrementally updates
// the order book and the summary. If parse_line throws runtime_error, or the stream can't be read,
// it stops, puts the reason in err and returns the summary so far. An invalid_argument from Order
// or OrderBook is caught and counted in rejected_orders, and the run carries on.
ReplaySummary replay(std::istream& in);

// Parses a single line and returns the Event for it: a NewLimitOrder or a CancelOrder. Throws
// runtime_error if the line is malformed.
Event parse_line(std::string_view line);
}  // namespace orderbook