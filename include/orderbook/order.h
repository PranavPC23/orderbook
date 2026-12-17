#pragma once

#include "orderbook/side.h"
#include "orderbook/types.h"

namespace orderbook {
class Order {
   public:
    explicit Order(OrderID id, Side side, Price price, Quantity quantity);

    OrderID id() const { return id_; }
    Side side() const { return side_; }
    Price price() const { return price_; }
    Quantity quantity() const { return quantity_; }
    Quantity remaining() const { return remaining_; }
    Quantity filled() const { return quantity_ - remaining_; }
    bool is_filled() const { return remaining_ == 0; }

    // Records a fill of q; returns the quantity still unfilled on this order.
    // Throws std::invalid_argument if q <= 0 or q > remaining().
    void fill(Quantity q);

   private:
    OrderID id_{};
    Side side_{};
    Price price_{};
    Quantity quantity_{};
    Quantity remaining_{};
};
}  // namespace orderbook