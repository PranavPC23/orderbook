#include "orderbook/side.h"

#include <stdexcept>

namespace orderbook {
Side opposite(Side side) {
    switch (side) {
        case Side::Buy:
            return Side::Sell;
        case Side::Sell:
            return Side::Buy;
    }
    throw std::invalid_argument("invalid Side");
}

std::string_view to_string(Side side) {
    switch (side) {
        case Side::Buy:
            return "Buy";
        case Side::Sell:
            return "Sell";
    }
    throw std::invalid_argument("invalid Side");
}
}  // namespace orderbook
