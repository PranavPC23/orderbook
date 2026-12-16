#include "orderbook/order.h"

#include <stdexcept>
#include <gtest/gtest.h>

namespace orderbook {
    namespace {
        TEST(OrderTest, NewOrderHasGivenFieldsAndNothingFilled) {
            Order o{1, Side::Buy, 1000, 50};
            EXPECT_EQ(o.id(), OrderID{1});
            EXPECT_EQ(o.side(), Side::Buy);
            EXPECT_EQ(o.price(), 1000);
            EXPECT_EQ(o.quantity(), 50);
            EXPECT_EQ(o.remaining(), 50);
            EXPECT_EQ(o.filled(), 0);
            EXPECT_FALSE(o.is_filled());
        }
        TEST(OrderTest, RejectZeroAndNegativeQuantity) {
            EXPECT_THROW(Order(1, Side::Buy, 1000, 0), std::invalid_argument);
            EXPECT_THROW(Order(1, Side::Buy, 1000, -5), std::invalid_argument);
        }
        TEST(OrderTest, RejectZeroAndNegativePrice) {
            EXPECT_THROW(Order(1, Side::Buy, 0, 50), std::invalid_argument);
            EXPECT_THROW(Order(1, Side::Buy, -100, 50), std::invalid_argument);
        }
        TEST(OrderTest, PartialFillReducesRemaining) {
            Order o{1, Side::Buy, 100, 50};
            o.fill(19);
            EXPECT_EQ(o.remaining(), 31);
            EXPECT_EQ(o.filled(), 19);
            EXPECT_FALSE(o.is_filled());
        }
        TEST(OrderTest, TwoFillsAccumulate) {
            Order o{1, Side::Buy, 100, 50};
            o.fill(10);
            EXPECT_EQ(o.remaining(), 40);
            EXPECT_EQ(o.filled(), 10);
            o.fill(10);
            EXPECT_EQ(o.remaining(), 30);
            EXPECT_EQ(o.filled(), 20);
        }
        TEST(OrderTest, ExactFillMarksFilled) {
            Order o{1, Side::Buy, 100, 50};
            o.fill(50);
            EXPECT_EQ(o.remaining(), 0);
            EXPECT_EQ(o.filled(), 50);
            EXPECT_TRUE(o.is_filled());
        }
        TEST(OrderTest, RejectZeroAndNegativeFill) {
            Order o{1, Side::Buy, 100, 50};
            EXPECT_THROW(o.fill(0), std::invalid_argument);
            EXPECT_THROW(o.fill(-1), std::invalid_argument);  // catches: check written as q == 0
            EXPECT_EQ(o.remaining(), 50);                      // catches: state changed before the throw
        }
        TEST(OrderTest, OverfillThrowsAndLeavesOrderUnchanged) {
            Order o{1, Side::Buy, 100, 50};
            o.fill(20);
            EXPECT_THROW(o.fill(31), std::invalid_argument);
            // catches: subtract first, then check
            EXPECT_EQ(o.remaining(), 30);
            EXPECT_EQ(o.filled(), 20);
            EXPECT_FALSE(o.is_filled());
            o.fill(30);  // catches: q >= remaining_ rejected (off-by-one at the boundary)
            EXPECT_TRUE(o.is_filled());
        }
        TEST(OrderTest, FillAfterFullFillThrows) {
            Order o{1, Side::Buy, 100, 50};
            o.fill(50);
            EXPECT_THROW(o.fill(1), std::invalid_argument);  // catches: no check once remaining is 0
            EXPECT_EQ(o.remaining(), 0);
        }
        TEST(OrderTest, GettersWorkOnConstSellOrder) {
            // Compile-time part: fails to build if any getter isn't const.
            // Runtime part: catches a constructor that hardcodes Side::Buy.
            const Order o{2, Side::Sell, 1000, 50};
            EXPECT_EQ(o.id(), OrderID{2});
            EXPECT_EQ(o.side(), Side::Sell);
            EXPECT_EQ(o.price(), 1000);
            EXPECT_EQ(o.quantity(), 50);
            EXPECT_EQ(o.remaining(), 50);
            EXPECT_EQ(o.filled(), 0);
            EXPECT_FALSE(o.is_filled());
        }
    }  // namespace
}  // namespace orderbook