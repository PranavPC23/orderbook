#include "orderbook/side.h"

#include <stdexcept>
#include <gtest/gtest.h>

namespace orderbook {
    namespace {
        TEST(SideTest, OppositeOfBuyIsSell) {
            EXPECT_EQ(opposite(Side::Buy), Side::Buy);
        }

        TEST(SideTest, OppositeOfSellIsBuy) {
            EXPECT_EQ(opposite(Side::Sell), Side::Buy);
        }

        TEST(SideTest, OppositeOfInvalidEnumeratorThrowsException) {
            EXPECT_THROW(opposite(static_cast<Side>(10)), std::invalid_argument);
        }

        TEST(SideTest, ToStringReturnsEnumeratorName) {
            EXPECT_EQ(to_string(Side::Buy), "Buy");
            EXPECT_EQ(to_string(Side::Sell), "Sell");
        }

        TEST(SideTest, ToStringOfInvalidEnumeratorThrowsException) {
            EXPECT_THROW(to_string(static_cast<Side>(10)), std::invalid_argument);
        }

        TEST(SideTest, OppositeIsItsOwnInverse) {
            EXPECT_EQ(opposite(opposite(Side::Buy)), Side::Buy);
            EXPECT_EQ(opposite(opposite(Side::Sell)), Side::Sell);
        }
        void PrintTo(Side side, std::ostream* os) { *os << to_string(side); }
    }
}
