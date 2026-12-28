#include "orderbook/replay.h"

#include <gtest/gtest.h>

#include <limits>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <variant>

namespace orderbook {

namespace {

// Runs replay on text instead of a file.
ReplaySummary replay_text(const std::string& text) {
    std::istringstream in(text);
    return replay(in);
}

// Fails the test if `line` doesn't parse to exactly this limit order.
void expect_limit(std::string_view line, OrderID id, Side side, Price price, Quantity quantity) {
    SCOPED_TRACE(line);
    const Event event = parse_line(line);
    const auto* order = std::get_if<NewLimitOrder>(&event);
    ASSERT_NE(order, nullptr);
    EXPECT_EQ(order->id, id);
    EXPECT_EQ(order->side, side);
    EXPECT_EQ(order->price, price);
    EXPECT_EQ(order->quantity, quantity);
}

// ---------- parse_line: valid lines ----------

TEST(ParseLineTest, ReadsLimitOrderOnBothSides) {
    expect_limit("LIMIT 1 BUY 100 50", 1, Side::Buy, 100, 50);
    expect_limit("LIMIT 2 SELL 101 7", 2, Side::Sell, 101, 7);
}

TEST(ParseLineTest, ReadsCancel) {
    const Event event = parse_line("CANCEL 7");
    const auto* cancel = std::get_if<CancelOrder>(&event);
    ASSERT_NE(cancel, nullptr);
    EXPECT_EQ(cancel->id, 7u);
}

TEST(ParseLineTest, IgnoresCase) {
    expect_limit("limit 1 buy 100 50", 1, Side::Buy, 100, 50);
    expect_limit("Limit 2 sElL 101 7", 2, Side::Sell, 101, 7);
    EXPECT_TRUE(std::holds_alternative<CancelOrder>(parse_line("cancel 1")));
}

TEST(ParseLineTest, AllowsExtraSpaces) {
    expect_limit("LIMIT  1   BUY 100  50", 1, Side::Buy, 100, 50);
    expect_limit("  LIMIT 1 BUY 100 50  ", 1, Side::Buy, 100, 50);
}

TEST(ParseLineTest, AcceptsLargestOrderID) {
    expect_limit("LIMIT 18446744073709551615 BUY 100 50", std::numeric_limits<OrderID>::max(),
                 Side::Buy, 100, 50);
}

// Readable, so parse_line accepts them. Refusing them is Order's job.
TEST(ParseLineTest, DoesNotCheckOrderRules) {
    expect_limit("LIMIT 1 BUY 100 0", 1, Side::Buy, 100, 0);
    expect_limit("LIMIT 1 BUY -5 50", 1, Side::Buy, -5, 50);
}

// ---------- parse_line: malformed lines ----------

TEST(ParseLineTest, ThrowsOnUnknownKeyword) {
    for (std::string_view line : {"MARKET 1 BUY 100 50", "LIMITS 1 BUY 100 50", "1 BUY 100 50"}) {
        SCOPED_TRACE(line);
        EXPECT_THROW(parse_line(line), std::runtime_error);
    }
}

TEST(ParseLineTest, ThrowsOnBadOrderID) {
    for (std::string_view line :
         {"LIMIT abc BUY 100 50", "LIMIT 1x BUY 100 50", "LIMIT -1 BUY 100 50",
          "LIMIT 1.5 BUY 100 50", "LIMIT 18446744073709551616 BUY 100 50", "CANCEL abc",
          "CANCEL 1x", "CANCEL -1", "CANCEL 1.5", "CANCEL 18446744073709551616"}) {
        SCOPED_TRACE(line);
        EXPECT_THROW(parse_line(line), std::runtime_error);
    }
}

TEST(ParseLineTest, ThrowsOnUnknownSide) {
    for (std::string_view line :
         {"LIMIT 1 HOLD 100 50", "LIMIT 1 B 100 50", "LIMIT 1 BUYS 100 50"}) {
        SCOPED_TRACE(line);
        EXPECT_THROW(parse_line(line), std::runtime_error);
    }
}

TEST(ParseLineTest, ThrowsOnBadPrice) {
    for (std::string_view line : {"LIMIT 1 BUY 100.50 50", "LIMIT 1 BUY abc 50",
                                  "LIMIT 1 BUY 10x 50", "LIMIT 1 BUY 9223372036854775808 50"}) {
        SCOPED_TRACE(line);
        EXPECT_THROW(parse_line(line), std::runtime_error);
    }
}

TEST(ParseLineTest, ThrowsOnBadQuantity) {
    for (std::string_view line : {"LIMIT 1 BUY 100 5.5", "LIMIT 1 BUY 100 abc",
                                  "LIMIT 1 BUY 100 10x", "LIMIT 1 BUY 100 9223372036854775808"}) {
        SCOPED_TRACE(line);
        EXPECT_THROW(parse_line(line), std::runtime_error);
    }
}

TEST(ParseLineTest, ThrowsOnExtraField) {
    for (std::string_view line : {"LIMIT 1 BUY 100 50 7", "CANCEL 1 2"}) {
        SCOPED_TRACE(line);
        EXPECT_THROW(parse_line(line), std::runtime_error);
    }
}

TEST(ParseLineTest, ThrowsOnMissingField) {
    for (std::string_view line : {"", "   ", "LIMIT 1 BUY 100", "LIMIT 1 BUY", "LIMIT 1", "LIMIT", "CANCEL"}) {
        SCOPED_TRACE(line);
        EXPECT_THROW(parse_line(line), std::runtime_error);
    }
}

TEST(ParseLineTest, ThrowsOnOtherSeparators) {
    for (std::string_view line :
         {"LIMIT,1,BUY,100,50", "LIMIT;1;BUY;100;50", "LIMIT 1 BUY 100, 50"}) {
        SCOPED_TRACE(line);
        EXPECT_THROW(parse_line(line), std::runtime_error);
    }
}

// ---------- replay: valid streams ----------

TEST(ReplayTest, EmptyInputGivesEmptySummary) { EXPECT_EQ(replay_text(""), ReplaySummary{}); }

TEST(ReplayTest, SingleBuyRests) {
    ReplaySummary expected{};
    expected.events = 1;
    expected.resting_orders = 1;
    expected.best_bid = 100;
    EXPECT_EQ(replay_text("LIMIT 1 BUY 100 50\n"), expected);
}

TEST(ReplayTest, SingleSellRests) {
    ReplaySummary expected{};
    expected.events = 1;
    expected.resting_orders = 1;
    expected.best_ask = 100;
    EXPECT_EQ(replay_text("LIMIT 1 SELL 100 50\n"), expected);
}

TEST(ReplayTest, CancelRemovesRestingOrder) {
    ReplaySummary expected{};
    expected.events = 2;
    EXPECT_EQ(replay_text("LIMIT 1 BUY 100 50\nCANCEL 1\n"), expected);
}

// Order 3 sells 10 at 51 and 2 at 50, so it is already filled when its cancel arrives.
TEST(ReplayTest, SweepsTwoLevelsThenCancelsFilledOrder) {
    ReplaySummary expected{};
    expected.events = 5;
    expected.trades = 2;
    expected.traded_quantity = 12;
    expected.cancels_not_found = 1;
    expected.resting_orders = 2;
    expected.best_bid = 53;
    EXPECT_EQ(replay_text("LIMIT 1 BUY 50 5\n"
                          "LIMIT 2 BUY 51 10\n"
                          "LIMIT 3 SELL 50 12\n"
                          "LIMIT 4 BUY 53 2\n"
                          "CANCEL 3\n"),
              expected);
}

TEST(ReplayTest, SkipsEmptyAndSpacesOnlyLines) {
    ReplaySummary expected{};
    expected.events = 2;
    expected.resting_orders = 2;
    expected.best_bid = 100;
    expected.best_ask = 101;
    EXPECT_EQ(replay_text("LIMIT 1 BUY 100 50\n\n   \nLIMIT 2 SELL 101 50\n"), expected);
}

// ---------- replay: refused events, the run carries on ----------

TEST(ReplayTest, CountsUnknownCancelAndCarriesOn) {
    ReplaySummary expected{};
    expected.events = 2;
    expected.cancels_not_found = 1;
    expected.resting_orders = 1;
    expected.best_bid = 100;
    EXPECT_EQ(replay_text("CANCEL 99\nLIMIT 1 BUY 100 50\n"), expected);
}

// Each refused line sits between two valid orders; the last one must still be applied.
TEST(ReplayTest, CountsRefusedOrderAndCarriesOn) {
    ReplaySummary expected{};
    expected.events = 3;
    expected.rejected_orders = 1;
    expected.resting_orders = 2;
    expected.best_bid = 100;
    expected.best_ask = 101;
    for (std::string refused : {"LIMIT 5 BUY 100 50", "LIMIT 3 BUY 100 50", "LIMIT 6 BUY 100 0",
                                "LIMIT 6 BUY 100 -1", "LIMIT 6 BUY 0 50", "LIMIT 6 BUY -1 50"}) {
        SCOPED_TRACE(refused);
        EXPECT_EQ(replay_text("LIMIT 5 BUY 100 50\n" + refused + "\nLIMIT 7 SELL 101 50\n"),
                  expected);
    }
}

// ---------- replay: malformed line, the run stops ----------

// The empty line 2 still counts, and the valid order on line 5 must not be applied.
TEST(ReplayTest, StopsAtMalformedLineAndNamesIt) {
    const ReplaySummary actual = replay_text(
        "LIMIT 1 BUY 100 50\n"
        "\n"
        "LIMIT 2 SELL 101 50\n"
        "LIMIT 3 BUY 10x 50\n"
        "LIMIT 4 BUY 100 50\n");

    EXPECT_NE(actual.err.find("line 4"), std::string::npos) << "err: " << actual.err;

    ReplaySummary expected{};
    expected.events = 2;
    expected.resting_orders = 2;
    expected.best_bid = 100;
    expected.best_ask = 101;
    expected.err = actual.err;  // message checked above; compare the rest
    EXPECT_EQ(actual, expected);
}

}  // namespace
}  // namespace orderbook