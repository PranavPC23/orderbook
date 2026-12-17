#include "orderbook/order.h"

#include <format>
#include <stdexcept>

namespace orderbook {

Order::Order(OrderID id, Side side, Price price, Quantity quantity)
    : id_(id), side_(side), price_(price), quantity_(quantity), remaining_(quantity) {
    if (price <= 0)
        throw std::invalid_argument(
            std::format("Price: {} cannot be less than or equal to zero.", price));
    if (quantity <= 0)
        throw std::invalid_argument(
            std::format("Quantity: {} cannot be less than or equal to zero", quantity));
}
void Order::fill(Quantity q) {
    if (q <= 0)
        throw std::invalid_argument(std::format("Fill {} cannot be less than or equal to zero", q));
    if (q > remaining_)
        throw std::invalid_argument(std::format("Fill {} exceeds remaining {}", q, remaining_));
    remaining_ -= q;
}
}  // namespace orderbook