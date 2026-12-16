#include "order_type.h"

#include <gtest/gtest.h>

#include <optional>

namespace exercises {
namespace {
// Exact names: also catches Limit/Market swapped, which the round trip can't see.
TEST(ToStringTest, ReturnsLimitForLimit) { EXPECT_EQ(to_string(OrderType::Limit), "Limit"); }
TEST(ToStringTest, ReturnsMarketForMarket) { EXPECT_EQ(to_string(OrderType::Market), "Market"); }

// Catches reading s[0] without checking empty().
TEST(ParseOrderTypeTest, ReturnsNulloptForEmptyInput) {
    EXPECT_EQ(parse_order_type(""), std::nullopt);
}
// Case-insensitive: catches a plain s == "Limit" comparison.
TEST(ParseOrderTypeTest, ParsesLimitInAnyCase) {
    EXPECT_EQ(parse_order_type("LIMIT"), OrderType::Limit);
    EXPECT_EQ(parse_order_type("limit"), OrderType::Limit);
}
TEST(ParseOrderTypeTest, ParsesMarketInAnyCase) {
    EXPECT_EQ(parse_order_type("MARKET"), OrderType::Market);
    EXPECT_EQ(parse_order_type("market"), OrderType::Market);
}
// Catches prefix/substring matching and a parse that trims silently.
TEST(ParseOrderTypeTest, ReturnsNulloptForUnknownText) {
    EXPECT_EQ(parse_order_type("Stop"), std::nullopt);
    EXPECT_EQ(parse_order_type("Lim"), std::nullopt);
    EXPECT_EQ(parse_order_type("Limits"), std::nullopt);
    EXPECT_EQ(parse_order_type(" Limit"), std::nullopt);
}

// Catches to_string and parse disagreeing on a name (e.g. "Mkt" vs "Market").
TEST(RoundTripTest, ParseOfToStringGivesBackLimit) {
    EXPECT_EQ(parse_order_type(to_string(OrderType::Limit)), OrderType::Limit);
}
TEST(RoundTripTest, ParseOfToStringGivesBackMarket) {
    EXPECT_EQ(parse_order_type(to_string(OrderType::Market)), OrderType::Market);
}
}  // namespace
}  // namespace exercises