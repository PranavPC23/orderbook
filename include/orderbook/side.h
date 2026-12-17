#pragma once
#include <string_view>
#include <cstdint>

namespace orderbook {
enum class Side : uint8_t { Buy, Sell };
Side opposite(Side side);
std::string_view to_string(Side side);
}  // namespace orderbook