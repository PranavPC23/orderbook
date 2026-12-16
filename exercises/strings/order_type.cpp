#include "order_type.h"

#include <stdexcept>
#include <string>

#include "string_utils.h"

namespace exercises {
std::string_view to_string(OrderType t) {
    switch (t) {
        case OrderType::Limit:
            return "Limit";
        case OrderType::Market:
            return "Market";
    }
    throw std::invalid_argument("to_string: Invalid OrderType parameter");
}
std::optional<OrderType> parse_order_type(std::string_view s) {
    std::string capitalised = to_upper_copy(s);

    if (capitalised == "LIMIT")
        return OrderType::Limit;
    else if (capitalised == "MARKET")
        return OrderType::Market;
    else
        return std::nullopt;
}
}  // namespace exercises
