#pragma once
#include <cstdint>
#include <optional>
#include <string_view>

namespace exercises {

enum class OrderType : std::uint8_t { Limit, Market };

std::string_view to_string(OrderType t);
std::optional<OrderType> parse_order_type(std::string_view s);
}  // namespace exercises
