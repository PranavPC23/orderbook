#pragma once

// Decisions:
// - Invalid input: duplicate order IDs, and partly/fully filled orders
//   (remaining != quantity) -> throw std::invalid_argument, similar to Order.
// - Crossing orders: today we simply add the order to its respective bid/ask
//   side. Known gap, fixed on Day 11 (an order that crosses the spread won't
//   rest; it fills first).
// - Empty side: best_bid()/best_ask() return std::nullopt; asking for the best
//   bid when the buy side is empty is not an error.

#include <cstddef>
#include <functional>
#include <list>
#include <map>
#include <optional>
#include <unordered_map>

#include "orderbook/order.h"
#include "orderbook/side.h"
#include "orderbook/types.h"

namespace orderbook {

class OrderBook {
   public:
    // Rests the limit order on its side. Throws std::invalid_argument on a duplicate
    // ID or an order with fills applied; the book is unchanged in that case.
    void add(Order o);

    std::optional<Price> best_bid() const;  // O(1); std::nullopt if no bids
    std::optional<Price> best_ask() const;  // O(1); std::nullopt if no asks

    // Number of resting orders. O(1).
    std::size_t size() const { return index_.size(); }

    // True if an order with this ID is resting. O(1) average.
    bool contains(OrderID id) const { return index_.contains(id); }

   private:
    // Buy side: price level -> orders in arrival order (FIFO).
    // Highest price at begin(). Find/insert level O(log L), best O(1).
    std::map<Price, std::list<Order>, std::greater<Price>> bid_side_;

    // Sell side: same layout, lowest price at begin().
    std::map<Price, std::list<Order>> ask_side_;

    // OrderID -> the order's position in its level's list. List iterators stay
    // valid when other orders are inserted/erased. Duplicate check and (Day 12)
    // cancel in O(1) average.
    std::unordered_map<OrderID, std::list<Order>::iterator> index_;
};

}  // namespace orderbook