#pragma once

// Decisions:
// - Invalid input: non-increasing order IDs (this covers duplicates), and
//   partly/fully filled orders (remaining != quantity) -> throw
//   std::invalid_argument, similar to Order. All checks run before any
//   matching, so the book is unchanged on a throw.
// - Order IDs: must be strictly increasing (the book sits behind a sequencer
//   that assigns them in arrival order). IDs start at 1. A fully filled ID can
//   never be reused, and only the last accepted ID is stored (O(1) memory).
// - Crossing orders: an incoming order that crosses the spread trades
//   immediately against the opposite side, best price first, oldest first
//   within a level, at the resting order's price. Whatever is left rests at
//   its own limit price.
// - Trades: add returns them in execution order as std::vector<Trade> (empty
//   vector = no allocation). Known optimisation candidate for the Day 15
//   benchmark (caller-provided buffer or callback).
// - Empty side: best_bid()/best_ask() return std::nullopt; asking for the best
//   bid when the buy side is empty is not an error.
// - Cancel: returns the quantity that was still open, or std::nullopt if the ID
//   isn't resting (unknown, already filled or already cancelled). Not an error:
//   a cancel often reaches the exchange just after the fill because of the lag between
//   the firm's orderbook and the actual orderbook.
// - Cancel cost: O(log L), because index_ stores only the position in the list,
//   so the level is looked up by price. Storing a pointer to the level would
//   make it O(1) average unless the level empties; revisit if the benchmark
//   shows it matters.
// - Ownership: bid_side_ and ask_side_ own the orders they store, i.e. they are
//   responsible for destroying them. index_ just stores iterators to those
//   orders.
// - Copying is deleted: a member-by-member copy would leave the copy's index_
//   pointing at the orders of the original book. A correct copy has to build
//   index_ from scratch, O(N) in the number of orders. No one needs one yet, so
//   a copy would most likely be a mistake; if we ever do, add a named clone().
// - Moving is an O(1) transfer of ownership. The nodes stay where they are in
//   memory, so the iterators in index_ stay valid and the default move is
//   correct. A moved-from book must only be assigned to or destroyed.

#include <cstddef>
#include <functional>
#include <list>
#include <map>
#include <optional>
#include <unordered_map>
#include <vector>

#include "orderbook/order.h"
#include "orderbook/side.h"
#include "orderbook/trade.h"
#include "orderbook/types.h"

namespace orderbook {

class OrderBook {
   public:
    // Move-only, see Decisions. Declaring the copies stops the compiler from
    // generating the moves and the default constructor, so ask for them back.
    OrderBook(const OrderBook&) = delete;
    OrderBook& operator=(const OrderBook&) = delete;

    OrderBook(OrderBook&& other) noexcept = default;
    OrderBook& operator=(OrderBook&& other) noexcept = default;

    OrderBook() = default;

    // Matches the limit order against the opposite side and returns the trades
    // in execution order; the remainder rests on its side. Throws
    // std::invalid_argument on a non-increasing ID or an order with fills
    // applied; the book is unchanged in that case.
    // O(log L) with no trades; O(k + m + log L) for k fills across m levels
    // (L = levels on the side being changed).
    std::vector<Trade> add(Order o);

    // Removes a resting order and returns its remaining quantity; std::nullopt
    // if no order with this ID is resting (the book is unchanged).
    // O(log L) average (L = levels on that side).
    std::optional<Quantity> cancel(OrderID id);

    std::optional<Price> best_bid() const;  // O(1); std::nullopt if no bids
    std::optional<Price> best_ask() const;  // O(1); std::nullopt if no asks

    // Number of resting orders. O(1).
    std::size_t size() const { return index_.size(); }

    // True if an order with this ID is resting. O(1) average.
    bool contains(OrderID id) const { return index_.contains(id); }

   private:
    // Matches `incoming` against `opposite` (asks for a buy, bids for a sell)
    // while it has quantity left and `crosses(incoming price, level price)`
    // holds. Fills both orders, appends one Trade per fill, and erases filled
    // orders (index first, then the list node) and empty levels.
    // Defined in order_book.cpp: only instantiated there.
    template <typename Levels, typename Crosses>
    void match(Order& incoming, Levels& opposite, Crosses crosses, std::vector<Trade>& trades);

    // Erases one resting order from its price level, and the level if it is now empty.
    template <typename Levels>
    void erase_from_level(Levels& levels, Price price, std::list<Order>::iterator order_it);

    // Puts an already-validated order at the back of its price level and
    // records it in index_. Used for a fresh order and for a remainder.
    void rest(const Order& o);

    // Buy side: price level -> orders in arrival order (FIFO).
    // Highest price at begin(). Find/insert level O(log L), best O(1).
    std::map<Price, std::list<Order>, std::greater<Price>> bid_side_;

    // Sell side: same layout, lowest price at begin().
    std::map<Price, std::list<Order>> ask_side_;

    // OrderID -> the order's position in its level's list; observes, doesn't
    // own. List iterators stay valid when other orders are inserted/erased, so
    // cancel doesn't have to scan the level.
    std::unordered_map<OrderID, std::list<Order>::iterator> index_;

    // Last accepted ID; the next one must be greater. 0 = none yet.
    OrderID last_id_{0};
};

}  // namespace orderbook