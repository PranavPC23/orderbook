#include "orderbook/order_book.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

#include "orderbook/order.h"
#include "orderbook/side.h"
#include "orderbook/trade.h"

namespace orderbook {
namespace {

// ---- Day 10: add, best bid/ask ----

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

// catches: implementations which add the order without checking the ID (IDs
// must be strictly increasing from Day 11, so a duplicate is rejected); also
// replacing/erasing the original on a duplicate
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

// ---- Day 11: matching + partial fills ----

Order buy(OrderID id, Price p, Quantity q) { return Order{id, Side::Buy, p, q}; }
Order sell(OrderID id, Price p, Quantity q) { return Order{id, Side::Sell, p, q}; }

// Requirement 8: after every add, best bid < best ask whenever both sides exist.
void expect_not_crossed(const OrderBook& book) {
    const auto bid = book.best_bid();
    const auto ask = book.best_ask();
    if (bid && ask) {
        EXPECT_LT(*bid, *ask);
    }
}

// catches: matching when the price doesn't cross (wrong comparison), or a
// non-crossing buy not resting
TEST(OrderBookMatchTest, NonCrossingBuyRestsWithNoTrades) {
    OrderBook book{};
    book.add(sell(1, 101, 5));
    const auto trades = book.add(buy(2, 100, 3));
    EXPECT_TRUE(trades.empty());
    EXPECT_EQ(book.size(), std::size_t{2});
    EXPECT_EQ(book.best_bid(), Price{100});
    EXPECT_EQ(book.best_ask(), Price{101});
    expect_not_crossed(book);
}

// catches: the same bugs on the sell side (the other template instantiation)
TEST(OrderBookMatchTest, NonCrossingSellRestsWithNoTrades) {
    OrderBook book{};
    book.add(buy(1, 100, 5));
    const auto trades = book.add(sell(2, 101, 3));
    EXPECT_TRUE(trades.empty());
    EXPECT_EQ(book.size(), std::size_t{2});
    EXPECT_EQ(book.best_bid(), Price{100});
    EXPECT_EQ(book.best_ask(), Price{101});
    expect_not_crossed(book);
}

// catches: `>` instead of `>=` for an incoming buy (equal price must trade);
// either index entry left behind when both orders fill exactly
TEST(OrderBookMatchTest, BuyAtBestAskPriceTrades) {
    OrderBook book{};
    book.add(sell(1, 101, 5));
    const auto trades = book.add(buy(2, 101, 5));
    const std::vector<Trade> expected{{2, 1, 101, 5}};
    EXPECT_EQ(trades, expected);
    EXPECT_EQ(book.size(), std::size_t{0});
    EXPECT_FALSE(book.contains(1));
    EXPECT_FALSE(book.contains(2));
    EXPECT_FALSE(book.best_bid().has_value());
    EXPECT_FALSE(book.best_ask().has_value());
}

// catches: `<` instead of `<=` for an incoming sell; buy/sell IDs swapped in
// the Trade
TEST(OrderBookMatchTest, SellAtBestBidPriceTrades) {
    OrderBook book{};
    book.add(buy(1, 100, 5));
    const auto trades = book.add(sell(2, 100, 5));
    const std::vector<Trade> expected{{1, 2, 100, 5}};
    EXPECT_EQ(trades, expected);
    EXPECT_EQ(book.size(), std::size_t{0});
}

// catches: trading at the incoming order's price instead of the resting
// order's (buy side)
TEST(OrderBookMatchTest, IncomingBuyTradesAtRestingAskPrice) {
    OrderBook book{};
    book.add(sell(1, 101, 5));
    const auto trades = book.add(buy(2, 105, 5));
    ASSERT_EQ(trades.size(), std::size_t{1});
    EXPECT_EQ(trades[0].price, Price{101});
}

// catches: the same price bug on the sell side
TEST(OrderBookMatchTest, IncomingSellTradesAtRestingBidPrice) {
    OrderBook book{};
    book.add(buy(1, 100, 5));
    const auto trades = book.add(sell(2, 95, 5));
    ASSERT_EQ(trades.size(), std::size_t{1});
    EXPECT_EQ(trades[0].price, Price{100});
}

// catches: a fully filled incoming order resting anyway; the resting order's
// remaining not reduced
TEST(OrderBookMatchTest, IncomingFullyFilledRestingPartiallyFilled) {
    OrderBook book{};
    book.add(sell(1, 101, 10));
    const auto first = book.add(buy(2, 101, 4));
    const std::vector<Trade> expected_first{{2, 1, 101, 4}};
    EXPECT_EQ(first, expected_first);
    EXPECT_FALSE(book.contains(2));
    EXPECT_TRUE(book.contains(1));
    EXPECT_EQ(book.size(), std::size_t{1});
    EXPECT_FALSE(book.best_bid().has_value());
    EXPECT_EQ(book.best_ask(), Price{101});

    // Order 1 must have exactly 6 left: a buy of 10 fills 6 and the remaining 4 rest.
    const auto second = book.add(buy(3, 101, 10));
    const std::vector<Trade> expected_second{{3, 1, 101, 6}};
    EXPECT_EQ(second, expected_second);
    EXPECT_FALSE(book.contains(1));
    EXPECT_EQ(book.best_bid(), Price{101});
    EXPECT_FALSE(book.best_ask().has_value());
    expect_not_crossed(book);
}

// catches: re-queueing a partially filled resting order at the back of its level
TEST(OrderBookMatchTest, PartiallyFilledRestingOrderKeepsQueuePosition) {
    OrderBook book{};
    book.add(sell(1, 101, 10));
    book.add(sell(2, 101, 5));
    book.add(buy(3, 101, 4));  // order 1 now has 6 left
    const auto trades = book.add(buy(4, 101, 8));
    const std::vector<Trade> expected{{4, 1, 101, 6}, {4, 2, 101, 2}};
    EXPECT_EQ(trades, expected);
    EXPECT_EQ(book.size(), std::size_t{1});  // order 2 with 3 left
    EXPECT_TRUE(book.contains(2));
}

// catches: newest-first (LIFO) within a level; stopping after the first fill;
// index entries left behind for filled orders
TEST(OrderBookMatchTest, OneLevelFillsOldestFirst) {
    OrderBook book{};
    book.add(sell(1, 101, 3));
    book.add(sell(2, 101, 3));
    book.add(sell(3, 101, 3));
    const auto trades = book.add(buy(4, 101, 9));
    const std::vector<Trade> expected{{4, 1, 101, 3}, {4, 2, 101, 3}, {4, 3, 101, 3}};
    EXPECT_EQ(trades, expected);
    EXPECT_EQ(book.size(), std::size_t{0});
    EXPECT_FALSE(book.contains(1));
    EXPECT_FALSE(book.contains(2));
    EXPECT_FALSE(book.contains(3));
    EXPECT_FALSE(book.best_ask().has_value());
}

// catches: matching in insertion order instead of price order; an empty level
// left in the map
TEST(OrderBookMatchTest, BuySweepsAskLevelsBestPriceFirstAndFullyFills) {
    OrderBook book{};
    book.add(sell(1, 103, 2));  // added out of price order on purpose
    book.add(sell(2, 101, 2));
    book.add(sell(3, 102, 2));
    const auto trades = book.add(buy(4, 103, 6));
    const std::vector<Trade> expected{{4, 2, 101, 2}, {4, 3, 102, 2}, {4, 1, 103, 2}};
    EXPECT_EQ(trades, expected);
    EXPECT_EQ(book.size(), std::size_t{0});
    EXPECT_FALSE(book.contains(4));
    EXPECT_FALSE(book.best_ask().has_value());
}

// catches: matching past the incoming limit price; the remainder not resting,
// or resting with the wrong quantity or price
TEST(OrderBookMatchTest, SweepStopsAtLimitAndRemainderRests) {
    OrderBook book{};
    book.add(sell(1, 101, 2));
    book.add(sell(2, 102, 2));
    book.add(sell(3, 105, 2));
    const auto trades = book.add(buy(4, 102, 10));
    const std::vector<Trade> expected{{4, 1, 101, 2}, {4, 2, 102, 2}};
    EXPECT_EQ(trades, expected);
    EXPECT_EQ(book.size(), std::size_t{2});  // order 3 and the remainder of order 4
    EXPECT_TRUE(book.contains(4));
    EXPECT_EQ(book.best_bid(), Price{102});
    EXPECT_EQ(book.best_ask(), Price{105});
    expect_not_crossed(book);

    // The remainder must be exactly 6: a sell of 10 at 102 fills 6, and 4 rest as an ask.
    const auto next = book.add(sell(5, 102, 10));
    const std::vector<Trade> expected_next{{4, 5, 102, 6}};
    EXPECT_EQ(next, expected_next);
    EXPECT_EQ(book.best_ask(), Price{102});
    expect_not_crossed(book);
}

// catches: the bid side matched lowest-first (wrong comparator), or sell-side
// remainder handling broken
TEST(OrderBookMatchTest, SellSweepsBidLevelsHighestFirstAndRemainderRests) {
    OrderBook book{};
    book.add(buy(1, 99, 2));
    book.add(buy(2, 101, 2));
    book.add(buy(3, 100, 2));
    const auto trades = book.add(sell(4, 100, 5));
    const std::vector<Trade> expected{{2, 4, 101, 2}, {3, 4, 100, 2}};
    EXPECT_EQ(trades, expected);
    EXPECT_EQ(book.best_bid(), Price{99});
    EXPECT_EQ(book.best_ask(), Price{100});  // 1 left of order 4
    EXPECT_EQ(book.size(), std::size_t{2});
    expect_not_crossed(book);
}

// catches: an emptied level left behind, so best_ask still reports it
TEST(OrderBookMatchTest, EmptiedLevelRemovedAndBestAskMoves) {
    OrderBook book{};
    book.add(sell(1, 101, 2));
    book.add(sell(2, 102, 2));
    book.add(buy(3, 101, 2));
    EXPECT_EQ(book.best_ask(), Price{102});
    EXPECT_EQ(book.size(), std::size_t{1});
    EXPECT_FALSE(book.contains(1));
}

// catches: any add that leaves the book crossed, over a mixed sequence on both sides
TEST(OrderBookMatchTest, NeverCrossedAfterAnyAdd) {
    OrderBook book{};
    book.add(buy(1, 100, 5));
    expect_not_crossed(book);
    book.add(sell(2, 102, 5));
    expect_not_crossed(book);
    book.add(buy(3, 103, 3));  // trades 3 @ 102
    expect_not_crossed(book);
    book.add(sell(4, 99, 4));  // trades 4 @ 100
    expect_not_crossed(book);
    book.add(buy(5, 102, 2));  // trades 2 @ 102
    expect_not_crossed(book);
    book.add(sell(6, 100, 9));  // trades 1 @ 100, 8 rest
    expect_not_crossed(book);
}

// catches: the ID check after matching starts (half-matched, then throw);
// non-increasing or duplicate IDs accepted
TEST(OrderBookMatchTest, NonIncreasingIdRejectedWithoutStateChange) {
    OrderBook book{};
    book.add(sell(1, 101, 5));
    book.add(buy(3, 100, 1));
    EXPECT_THROW(book.add(buy(2, 101, 5)), std::invalid_argument);  // crosses, but ID 2 < 3
    EXPECT_THROW(book.add(buy(3, 101, 5)), std::invalid_argument);  // duplicate
    EXPECT_EQ(book.size(), std::size_t{2});
    EXPECT_FALSE(book.contains(2));
    EXPECT_EQ(book.best_ask(), Price{101});

    // Order 1 must be untouched: all 5 still there.
    const auto trades = book.add(buy(4, 101, 5));
    const std::vector<Trade> expected{{4, 1, 101, 5}};
    EXPECT_EQ(trades, expected);
}

// catches: a pre-filled incoming order rejected only after it already matched, last_id moved even
// after reject
TEST(OrderBookMatchTest, PreFilledOrderRejectedWithoutStateChange) {
    OrderBook book{};
    book.add(sell(1, 101, 5));
    Order o = buy(2, 101, 5);
    o.fill(2);
    EXPECT_THROW(book.add(o), std::invalid_argument);
    EXPECT_EQ(book.size(), std::size_t{1});
    EXPECT_FALSE(book.contains(2));
    EXPECT_EQ(book.best_ask(), Price{101});
    EXPECT_NO_THROW(
        book.add(sell(2, 105, 5)));  // id 2 was rejected, but last_id must not have moved.
    EXPECT_TRUE(book.contains(2));
}
// catches: last_id_ updated only when an order rests, so a fully filled incoming ID can be reused.
TEST(OrderBookMatchTest, RejectOrderWhichReusesFullyFilledOrderID) {
    OrderBook book{};
    book.add(sell(1, 101, 5));
    book.add(buy(2, 101, 5));  // fully filled, never rests → last_id_ stays 1
    EXPECT_THROW(book.add(buy(2, 100, 1)), std::invalid_argument);
}

// ---- Day 12: cancel ----

// catches: returning the original quantity instead of what's left
TEST(OrderBookCancelTest, CancelPartlyFilledReturnsRemaining) {
    OrderBook book{};
    book.add(sell(1, 101, 10));
    book.add(buy(2, 101, 4));  // fills 4 of order 1
    EXPECT_EQ(book.cancel(1), Quantity{6});
    EXPECT_EQ(book.size(), std::size_t{0});
    EXPECT_FALSE(book.contains(1));
    EXPECT_FALSE(book.best_ask().has_value());
}

// catches: implementations working for only the sell side; touching the other side
TEST(OrderBookCancelTest, CancelBidSideOrder) {
    OrderBook book{};
    book.add(buy(1, 100, 5));
    book.add(sell(2, 102, 7));
    EXPECT_EQ(book.cancel(1), Quantity{5});
    EXPECT_EQ(book.size(), std::size_t{1});
    EXPECT_FALSE(book.contains(1));
    EXPECT_TRUE(book.contains(2));
    EXPECT_FALSE(book.best_bid().has_value());
    EXPECT_EQ(book.best_ask(), Price{102});
}

// catches: implementations working for only the buy side; touching the other side
TEST(OrderBookCancelTest, CancelSellSideOrder) {
    OrderBook book{};
    book.add(buy(1, 100, 5));
    book.add(sell(2, 102, 7));
    EXPECT_EQ(book.cancel(2), Quantity{7});
    EXPECT_EQ(book.size(), std::size_t{1});
    EXPECT_TRUE(book.contains(1));
    EXPECT_FALSE(book.contains(2));
    EXPECT_EQ(book.best_bid(), Price{100});
    EXPECT_FALSE(book.best_ask().has_value());
}

// catches: undefined behaviour for an unknown ID (using find's result without checking for end())
TEST(OrderBookCancelTest, CancelUnknownIdReturnsNullopt) {
    OrderBook book{};
    EXPECT_FALSE(book.cancel(1).has_value());  // empty book
    book.add(buy(1, 100, 5));
    book.add(sell(2, 102, 7));
    EXPECT_FALSE(book.cancel(99).has_value());
    EXPECT_EQ(book.size(), std::size_t{2});
    EXPECT_EQ(book.best_bid(), Price{100});
    EXPECT_EQ(book.best_ask(), Price{102});
}

// catches: an ID left in index_ after a full fill (the cancel would use a dangling iterator)
TEST(OrderBookCancelTest, CancelFilledOrderReturnsNullopt) {
    OrderBook book{};
    book.add(sell(1, 101, 5));
    book.add(sell(2, 101, 5));
    book.add(buy(3, 101, 5));  // fills order 1 completely; order 3 never rests
    EXPECT_FALSE(book.cancel(1).has_value());
    EXPECT_FALSE(book.cancel(3).has_value());
    EXPECT_EQ(book.size(), std::size_t{1});
    EXPECT_TRUE(book.contains(2));
    EXPECT_EQ(book.best_ask(), Price{101});
}

// catches: cancel forgetting to erase the ID from index_
TEST(OrderBookCancelTest, CancelTwiceReturnsNulloptSecondTime) {
    OrderBook book{};
    book.add(buy(1, 100, 5));
    book.add(buy(2, 100, 3));
    EXPECT_EQ(book.cancel(1), Quantity{5});
    EXPECT_FALSE(book.cancel(1).has_value());
    EXPECT_EQ(book.size(), std::size_t{1});
    EXPECT_TRUE(book.contains(2));
    EXPECT_EQ(book.best_bid(), Price{100});
}

// catches: an emptied bid level left in the map (best_bid would still say 100)
TEST(OrderBookCancelTest, CancelLastOrderAtBestBidMovesBestDown) {
    OrderBook book{};
    book.add(buy(1, 100, 5));
    book.add(buy(2, 99, 5));
    EXPECT_EQ(book.cancel(1), Quantity{5});
    EXPECT_EQ(book.best_bid(), Price{99});
}

// catches: an emptied ask level left in the map (best_ask would still say 101)
TEST(OrderBookCancelTest, CancelLastOrderAtBestAskMovesBestUp) {
    OrderBook book{};
    book.add(sell(1, 101, 5));
    book.add(sell(2, 102, 5));
    EXPECT_EQ(book.cancel(1), Quantity{5});
    EXPECT_EQ(book.best_ask(), Price{102});
}

// catches: removing the best level instead of the cancelled order's own level
TEST(OrderBookCancelTest, CancelAwayFromBestLeavesBestAlone) {
    OrderBook book{};
    book.add(buy(1, 100, 5));
    book.add(buy(2, 99, 5));
    book.add(buy(3, 98, 5));
    EXPECT_EQ(book.cancel(2), Quantity{5});
    EXPECT_EQ(book.best_bid(), Price{100});

    // Level 99 is gone, 100 and 98 are still there.
    const auto trades = book.add(sell(4, 98, 10));
    const std::vector<Trade> expected{{1, 4, 100, 5}, {3, 4, 98, 5}};
    EXPECT_EQ(trades, expected);
}

// The next three show who is first in the queue by trading against the level.

// catches: erasing the wrong order; the next order not moving to the front
TEST(OrderBookCancelTest, CancelFrontOfLevelKeepsOrderOfOthers) {
    OrderBook book{};
    book.add(buy(1, 100, 1));
    book.add(buy(2, 100, 2));
    book.add(buy(3, 100, 3));
    EXPECT_EQ(book.cancel(1), Quantity{1});
    const auto trades = book.add(sell(4, 100, 5));
    const std::vector<Trade> expected{{2, 4, 100, 2}, {3, 4, 100, 3}};
    EXPECT_EQ(trades, expected);
}

// catches: always erasing the front (pop_front) or the back of the level; removing the whole level
TEST(OrderBookCancelTest, CancelMiddleOfLevelKeepsOrderOfOthers) {
    OrderBook book{};
    book.add(sell(1, 101, 1));
    book.add(sell(2, 101, 2));
    book.add(sell(3, 101, 3));
    EXPECT_EQ(book.cancel(2), Quantity{2});
    const auto trades = book.add(buy(4, 101, 4));
    const std::vector<Trade> expected{{4, 1, 101, 1}, {4, 3, 101, 3}};
    EXPECT_EQ(trades, expected);
}

// catches: a new order not joining behind the others after the back was cancelled
TEST(OrderBookCancelTest, CancelBackOfLevelThenNewOrderJoinsBehind) {
    OrderBook book{};
    book.add(buy(1, 100, 1));
    book.add(buy(2, 100, 2));
    book.add(buy(3, 100, 3));
    EXPECT_EQ(book.cancel(3), Quantity{3});
    book.add(buy(4, 100, 4));
    const auto trades = book.add(sell(5, 100, 7));
    const std::vector<Trade> expected{{1, 5, 100, 1}, {2, 5, 100, 2}, {4, 5, 100, 4}};
    EXPECT_EQ(trades, expected);
}

// catches: cancel changing last_id_, so a cancelled ID could be used again
TEST(OrderBookCancelTest, CancelledIdCannotBeReused) {
    OrderBook book{};
    book.add(buy(1, 100, 5));
    EXPECT_EQ(book.cancel(1), Quantity{5});
    EXPECT_THROW(book.add(buy(1, 100, 5)), std::invalid_argument);
    EXPECT_EQ(book.size(), std::size_t{0});
}

// ---- Day 14: moving a book ----

static_assert(!std::is_copy_constructible_v<OrderBook>);
static_assert(!std::is_copy_assignable_v<OrderBook>);
static_assert(std::is_nothrow_move_constructible_v<OrderBook>);
static_assert(std::is_nothrow_move_assignable_v<OrderBook>);
static_assert(std::is_default_constructible_v<OrderBook>);

// Buys: 5 and 3 at 100, 4 at 99. Sells: 2 and 6 at 105, 1 at 106. Last ID is 6.
// Returning a local book only compiles because a book can be moved.
OrderBook make_book() {
    OrderBook book{};
    book.add(buy(1, 100, 5));
    book.add(buy(2, 100, 3));
    book.add(buy(3, 99, 4));
    book.add(sell(4, 105, 2));
    book.add(sell(5, 105, 6));
    book.add(sell(6, 106, 1));
    return book;
}

// Crosses both sides completely and compares every trade.
void expect_sweeps_match_make_book(OrderBook& book) {
    const auto buys_hit = book.add(sell(7, 99, 12));
    const std::vector<Trade> expected_buys{{1, 7, 100, 5}, {2, 7, 100, 3}, {3, 7, 99, 4}};
    EXPECT_EQ(buys_hit, expected_buys);

    const auto sells_hit = book.add(buy(8, 106, 9));
    const std::vector<Trade> expected_sells{{8, 4, 105, 2}, {8, 5, 105, 6}, {8, 6, 106, 1}};
    EXPECT_EQ(sells_hit, expected_sells);

    EXPECT_EQ(book.size(), std::size_t{0});
    EXPECT_FALSE(book.best_bid().has_value());
    EXPECT_FALSE(book.best_ask().has_value());
}

// Cancels every order; the best prices show that it's gone from its level too.
void expect_cancels_match_make_book(OrderBook& book) {
    EXPECT_EQ(book.cancel(1), Quantity{5});
    EXPECT_EQ(book.cancel(2), Quantity{3});
    EXPECT_EQ(book.best_bid(), Price{99});
    EXPECT_EQ(book.cancel(3), Quantity{4});
    EXPECT_FALSE(book.best_bid().has_value());
    EXPECT_EQ(book.cancel(4), Quantity{2});
    EXPECT_EQ(book.cancel(5), Quantity{6});
    EXPECT_EQ(book.best_ask(), Price{106});
    EXPECT_EQ(book.cancel(6), Quantity{1});
    EXPECT_FALSE(book.best_ask().has_value());
    EXPECT_EQ(book.size(), std::size_t{0});
}

// catches: orders lost, reordered or on the wrong side after a move
TEST(OrderBookMoveTest, MovedBookTradesEveryOrder) {
    OrderBook source = make_book();
    OrderBook book = std::move(source);
    EXPECT_EQ(book.size(), std::size_t{6});
    expect_sweeps_match_make_book(book);
}

// Matching never uses the iterators in index_, only cancel does.
// catches: index_ still pointing at orders of the old book
TEST(OrderBookMoveTest, MovedBookCancelsEveryOrder) {
    OrderBook source = make_book();
    OrderBook book = std::move(source);
    expect_cancels_match_make_book(book);
}

// catches: last_id_ not coming along, so an old ID could be used again
TEST(OrderBookMoveTest, MovedBookStillRejectsOldIds) {
    OrderBook source = make_book();
    OrderBook book = std::move(source);
    // Cancel it first: a resting ID would be rejected even without last_id_.
    EXPECT_EQ(book.cancel(6), Quantity{1});
    EXPECT_THROW(book.add(buy(6, 90, 1)), std::invalid_argument);
    EXPECT_NO_THROW(book.add(buy(7, 90, 1)));
}

// catches: the two books being merged; the old orders leaking (ASan build)
TEST(OrderBookMoveTest, MoveIntoABookWithOrdersReplacesThem) {
    OrderBook book{};
    book.add(buy(10, 101, 1));
    book.add(sell(11, 104, 1));
    OrderBook source = make_book();
    book = std::move(source);
    EXPECT_FALSE(book.contains(10));
    EXPECT_FALSE(book.contains(11));
    EXPECT_EQ(book.size(), std::size_t{6});
    EXPECT_EQ(book.best_bid(), Price{100});
    EXPECT_EQ(book.best_ask(), Price{105});
    // Uses IDs 7 and 8, so this also needs the new last ID (6), not the old one (11).
    expect_sweeps_match_make_book(book);
}

// catches: index_ and the orders coming from different books
TEST(OrderBookMoveTest, CancelWorksAfterMovingIntoABookWithOrders) {
    OrderBook book{};
    book.add(buy(10, 101, 1));
    OrderBook source = make_book();
    book = std::move(source);
    EXPECT_EQ(book.cancel(10), std::nullopt);
    expect_cancels_match_make_book(book);
}
}  // namespace
}  // namespace orderbook