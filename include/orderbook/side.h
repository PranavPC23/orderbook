#pragma once
#include <string_view>

namespace orderbook {
enum class Side { Buy, Sell };
Side opposite(Side side);
std::string_view to_string(Side side);
}  // namespace orderbook