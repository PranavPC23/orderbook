#include "orderbook/side.h"

#include <stdexcept>
#include <climits>
#include <gtest/gtest.h>

namespace orderbook {
    namespace {
        TEST(SideTest, OppositeOfBuyIsSell) {
            EXPECT_EQ(opposite(Side::Buy), Side::Sell);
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
        TEST(AddressTest, HeapBufferOverflow) {
            int *p = new int[3]{1, 2, 3};
            int x = p[3];
            EXPECT_GE(x, INT_MIN);
            delete[] p;
        }
    }
    void PrintTo(Side side, std::ostream* os) { *os << to_string(side); }
}
