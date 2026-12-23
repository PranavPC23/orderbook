#include "orderbook/order_book.h"

#include <algorithm>
#include <cassert>
#include <format>
#include <stdexcept>

#include "orderbook/side.h"

namespace orderbook {

std::vector<Trade> OrderBook::add(Order o) {
    if (contains(o.id()))
        throw std::invalid_argument(std::format(
            "Order with id: {} already exists",
            o.id()));  // redundant with the last_id_ check; kept for a clearer error message.
    if (o.is_filled())
        throw std::invalid_argument(
            std::format("Cannot add a fully filled order with id: {}", o.id()));
    if (o.remaining() != o.quantity())
        throw std::invalid_argument(std::format(
            "Cannot add a partially filled order with id: {}, remaining: {}, quantity: {}", o.id(),
            o.remaining(), o.quantity()));
    if (o.id() <= last_id_)
        throw std::invalid_argument(
            std::format("Order ID: {} must be strictly greater than the last accepted ID: {}",
                        o.id(), last_id_));
    last_id_ = o.id();
    std::vector<Trade> trades;
    if (o.side() == Side::Buy) {
        match(o, ask_side_, [](Price mine, Price lvl) { return mine >= lvl; }, trades);
    } else {
        match(o, bid_side_, [](Price mine, Price lvl) { return mine <= lvl; }, trades);
    }
    if (!o.is_filled()) rest(o);
    return trades;
}

template <typename Levels, typename Crosses>
void OrderBook::match(Order& incoming, Levels& opposite, Crosses crosses,
                      std::vector<Trade>& trades) {
    while (!opposite.empty() && crosses(incoming.price(), opposite.begin()->first) &&
           incoming.remaining() > 0) {
        auto it = opposite.begin();
        // Match the incoming order to the first order of the opposite side
        Order& matched_order = *((it->second).begin());
        Quantity trade_quantity = std::min(incoming.remaining(), matched_order.remaining());
        // fill the incoming and the matched_order with the trade_quantity
        matched_order.fill(trade_quantity);
        incoming.fill(trade_quantity);
        // log the trade in the vector<trades>
        if (incoming.side() == Side::Buy) {
            trades.push_back({incoming.id(), matched_order.id(), it->first, trade_quantity});
        } else {
            trades.push_back({matched_order.id(), incoming.id(), it->first, trade_quantity});
        }
        // once the trade has been recorded, if the matched_order has been completely filled,
        // delete it from the opposite map, index_ map, and if price level becomes empty delete that
        // as well.
        if (matched_order.is_filled()) {
            index_.erase(matched_order.id());
            (it->second).pop_front();
            if ((it->second).empty()) opposite.erase(it);
        }
    }
}
void OrderBook::rest(const Order& o) {
    if (o.side() == Side::Buy) {
        std::list<Order>& price_level = bid_side_[o.price()];
        auto it = price_level.insert(
            price_level.end(),
            o);  // copies the order into the level, same as push_back, but returns an iterator
        index_[it->id()] = it;
    } else {
        std::list<Order>& price_level = ask_side_[o.price()];
        auto it = price_level.insert(
            price_level.end(),
            o);  // copies the order into the level, same as push_back, but returns an iterator
        index_[it->id()] = it;
    }
}
std::optional<Price> OrderBook::best_bid() const {
    if (bid_side_.empty()) return std::nullopt;
    return bid_side_.begin()->first;
}
std::optional<Price> OrderBook::best_ask() const {
    if (ask_side_.empty()) return std::nullopt;
    return ask_side_.begin()->first;
}
template <typename Levels>
void OrderBook::erase_from_level(Levels& levels, Price price, std::list<Order>::iterator order_it) {
    auto price_level = levels.find(price);
    assert(price_level != levels.end());
    (price_level->second).erase(order_it);
    if (price_level->second.empty()) levels.erase(price_level);
}

std::optional<Quantity> OrderBook::cancel(OrderID id) {
    auto it = index_.find(id);
    if (it == index_.end()) return std::nullopt;
    // Copy, not a reference: otherwise the final return statement would be reading freed memory.
    const Order order = *(it->second);
    if (order.side() == Side::Buy) {
        erase_from_level(bid_side_, order.price(), it->second);
    } else {
        erase_from_level(ask_side_, order.price(), it->second);
    }
    index_.erase(it);
    return order.remaining();
}
}  // namespace orderbook