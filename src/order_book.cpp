#include "orderbook/order_book.h"

#include <format>
#include <stdexcept>

#include "orderbook/side.h"

namespace orderbook {

std::vector<Trade> OrderBook::add(Order o) {
    if (contains(o.id()))
        throw std::invalid_argument(std::format("Order with id: {} already exists", o.id()));
    if (o.is_filled())
        throw std::invalid_argument(
            std::format("Cannot add a fully filled order with id: {}", o.id()));
    if (o.remaining() != o.quantity())
        throw std::invalid_argument(std::format(
            "Cannot add a partially filled order with id: {}, remaining: {}, quantity: {}", o.id(),
            o.remaining(), o.quantity()));
    if (o.side() == Side::Buy) {
        std::list<Order>& price_level = bid_side_[o.price()];
        auto it = price_level.insert(price_level.end(),
                                     std::move(o));  // same as push_back, but returns an iterator
        index_[it->id()] = it;
    } else {
        std::list<Order>& price_level = ask_side_[o.price()];
        auto it = price_level.insert(price_level.end(),
                                     std::move(o));  // same as push_back, but returns an iterator
        index_[it->id()] = it;
    }
    return {};
}
std::optional<Price> OrderBook::best_bid() const {
    if (bid_side_.empty()) return std::nullopt;
    return bid_side_.begin()->first;
}
std::optional<Price> OrderBook::best_ask() const {
    if (ask_side_.empty()) return std::nullopt;
    return ask_side_.begin()->first;
}
}  // namespace orderbook