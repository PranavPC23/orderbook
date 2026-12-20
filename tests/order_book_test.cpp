#include "orderbook/order_book.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <stdexcept>

#include "orderbook/order.h"
#include "orderbook/side.h"

namespace orderbook {
namespace {

// catches: routing bug: add puts a Buy order on the ask side (flipped if), or
// puts every order on one side
TEST(OrderBookTest, AddBuyRestsOnBidSide) {
    OrderBook book{};
    Order o{1, Side::Buy, 50, 5};
    book.add(o);
    EXPECT_EQ(book.size(), std::size_t{1});
    EXPECT_TRUE(book.contains(1));
    EXPECT_EQ(book.best_bid(), Price{50});
    EXPECT_FALSE(book.best_ask().has_value());
}

// catches: routing bug: add puts a Sell order on the bid side, or puts every
// order on one side
TEST(OrderBookTest, AddSellRestsOnAskSide) {
    OrderBook book{};
    Order o{1, Side::Sell, 55, 5};
    book.add(o);
    EXPECT_EQ(book.size(), std::size_t{1});
    EXPECT_TRUE(book.contains(1));
    EXPECT_EQ(book.best_ask(), Price{55});
    EXPECT_FALSE(book.best_bid().has_value());
}

// catches: implementations which have a map price -> order instead of a list
// (second order overwrites the first)
TEST(OrderBookTest, TwoOrdersAtSamePriceBothRest) {
    OrderBook book{};
    book.add(Order{1, Side::Buy, 50, 5});
    book.add(Order{2, Side::Buy, 50, 3});
    EXPECT_EQ(book.size(), std::size_t{2});
    EXPECT_TRUE(book.contains(1));
    EXPECT_TRUE(book.contains(2));
    EXPECT_EQ(book.best_bid(), Price{50});
    EXPECT_FALSE(book.best_ask().has_value());
}

// catches: implementations which add the order without checking if the ID is
// already present; also replacing/erasing the original on a duplicate
TEST(OrderBookTest, RejectsDuplicateIdSameSide) {
    OrderBook book{};
    book.add(Order{1, Side::Buy, 50, 5});
    EXPECT_THROW(book.add(Order{1, Side::Buy, 60, 5}), std::invalid_argument);
    EXPECT_EQ(book.size(), std::size_t{1});
    EXPECT_TRUE(book.contains(1));
    EXPECT_EQ(book.best_bid(), Price{50});  // original kept, not replaced by 60
}

// catches: implementations which check if the ID exists only on their own side
TEST(OrderBookTest, RejectsDuplicateIdOtherSide) {
    OrderBook book{};
    book.add(Order{1, Side::Buy, 50, 5});
    EXPECT_THROW(book.add(Order{1, Side::Sell, 55, 5}), std::invalid_argument);
    EXPECT_EQ(book.size(), std::size_t{1});
    EXPECT_EQ(book.best_bid(), Price{50});
    EXPECT_FALSE(book.best_ask().has_value());
}

// catches: checking only is_filled(): a partially filled order has
// is_filled() == false, so it must be rejected via remaining != quantity
TEST(OrderBookTest, RejectsPartiallyFilledOrder) {
    OrderBook book{};
    Order o{1, Side::Buy, 50, 5};
    o.fill(2);
    EXPECT_THROW(book.add(o), std::invalid_argument);
    EXPECT_EQ(book.size(), std::size_t{0});
    EXPECT_FALSE(book.contains(1));
    EXPECT_FALSE(book.best_bid().has_value());
}

// catches: no fill check at all
TEST(OrderBookTest, RejectsFullyFilledOrder) {
    OrderBook book{};
    Order o{1, Side::Sell, 55, 5};
    o.fill(5);
    EXPECT_THROW(book.add(o), std::invalid_argument);
    EXPECT_EQ(book.size(), std::size_t{0});
    EXPECT_FALSE(book.contains(1));
    EXPECT_FALSE(book.best_ask().has_value());
}

// catches: dropping or rejecting a crossing order. Documents the Day 10
// decision (no matching yet); changes on Day 11
TEST(OrderBookTest, CrossingOrderRestsToday) {
    OrderBook book{};
    book.add(Order{1, Side::Sell, 48, 5});
    book.add(Order{2, Side::Buy, 50, 5});  // bid above the best ask: crosses
    EXPECT_EQ(book.size(), std::size_t{2});
    EXPECT_EQ(book.best_bid(), Price{50});
    EXPECT_EQ(book.best_ask(), Price{48});
}

// catches: sentinel values instead of nullopt; calling begin() on an empty map
// (UB, crashes under ASan)
TEST(OrderBookTest, EmptyBookHasNoBestPrices) {
    const OrderBook book{};
    EXPECT_EQ(book.size(), std::size_t{0});
    EXPECT_FALSE(book.best_bid().has_value());
    EXPECT_FALSE(book.best_ask().has_value());
}

// catches: best bid is the first order / the last added / the lowest price
// (wrong comparator)
TEST(OrderBookTest, BestBidIsHighestPrice) {
    OrderBook book{};
    book.add(Order{1, Side::Buy, 100, 5});
    book.add(Order{2, Side::Buy, 105, 5});
    book.add(Order{3, Side::Buy, 101, 5});
    EXPECT_EQ(book.best_bid(), Price{105});
}

// catches: best ask is the first order / the last added / the highest price
// (wrong comparator)
TEST(OrderBookTest, BestAskIsLowestPrice) {
    OrderBook book{};
    book.add(Order{1, Side::Sell, 105, 5});
    book.add(Order{2, Side::Sell, 100, 5});
    book.add(Order{3, Side::Sell, 103, 5});
    EXPECT_EQ(book.best_ask(), Price{100});
}

}  // namespace
}  // namespace orderbook