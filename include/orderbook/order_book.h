#pragma once

// Decisions:
// - Bad input throws std::invalid_argument, same as Order. That means an order
//   that is already partly/fully filled, or an ID that isn't bigger than the
//   last one. We check everything before matching, so if add throws, the book
//   hasn't changed.
// - IDs start at 1 and have to keep increasing, because the orders come from a
//   sequencer. So we only need to remember the last ID, and a duplicate can
//   never get in.
// - If an incoming order crosses the spread, it trades right away: best price
//   first, and oldest order first at the same price. The trade happens at the
//   resting order's price. Whatever is left rests at its own price.
// - add returns the trades in the order they happened. An empty vector doesn't
//   allocate, but a non-empty one does, so check this in the benchmark.
// - best_bid/best_ask return nullopt if that side is empty, since that's not an
//   error.
// - cancel returns the quantity that was still open, or nullopt if the order
//   isn't in the book. Also not an error: a cancel often reaches the exchange
//   just after the fill because of the lag between the firm's orderbook and the
//   actual orderbook.
// - cancel is O(log L) because index_ only knows the position in the list, so we
//   have to find the price level first. We could store the level too, but only
//   if the benchmark shows that it matters.
// - bid_side_ and ask_side_ own the orders, i.e. they are responsible for
//   destroying them. index_ just stores iterators to them.
// - A book can't be copied. The default copy also copies the iterators in
//   index_, so they would still point to the orders in the original book. We
//   would have to build index_ from scratch, which is O(N), and no one needs a
//   copy right now. If we ever do, we can add something like book.clone().
// - A book can be moved in O(1). The nodes stay at the same place in memory, so
//   the iterators in index_ stay valid and the default move works. Don't use the
//   old book after that.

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