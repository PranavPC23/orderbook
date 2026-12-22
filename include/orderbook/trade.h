#pragma once
#include "orderbook/types.h"

namespace orderbook {
struct Trade {
    OrderID bid_side_id{};
    OrderID ask_side_id{};
    Price price{};
    Quantity quantity{};

    bool operator==(const Trade& other) const = default;
};
}  // namespace orderbook
