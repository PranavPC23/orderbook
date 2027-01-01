#include "latency_stats.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace orderbook::bench {
namespace {

// catches: a missing check for empty input, which reads index -1
TEST(PercentileTest, EmptySortedVectorThrows) {
    for (std::size_t i = 1; i <= 1000; ++i) {
        EXPECT_THROW(percentile(i, std::vector<std::int64_t>{}), std::invalid_argument);
    }
}

// catches: accepting 0, which gives position 0 and reads index -1
TEST(PercentileTest, PerMilleZeroThrows) {
    EXPECT_THROW(percentile(0, std::vector<std::int64_t>{10, 20, 30}), std::invalid_argument);
}

// catches: a missing upper limit, or one that is off by one
TEST(PercentileTest, PerMilleGreaterThanThousandThrows) {
    EXPECT_THROW(percentile(1001, std::vector<std::int64_t>{10, 20, 30}), std::invalid_argument);
    EXPECT_THROW(percentile(1002, std::vector<std::int64_t>{10, 20, 30}), std::invalid_argument);
}

// catches: rejecting 1 or 1000, which are allowed; rounding down to position 0
TEST(PercentileTest, SingleElementSorted) {
    for (std::size_t i = 1; i <= 1000; i++) {
        EXPECT_EQ(percentile(i, std::vector<std::int64_t>{10}), 10) << "per mille " << i;
    }
}

// 7 * 0.5 = 3.5, so position 4.
// catches: rounding down; returning the position or the index instead of the value
TEST(PercentileTest, RoundsThePositionUp) {
    const std::vector<std::int64_t> samples{10, 20, 30, 40, 50, 60, 70};
    EXPECT_EQ(percentile(500, samples), 40);
}

// 6 * 0.5 = 3 exactly, so position 3.
// catches: adding 1000 instead of 999 before dividing; sorted[position]
TEST(PercentileTest, KeepsAnExactPosition) {
    const std::vector<std::int64_t> samples{10, 20, 30, 40, 50, 60};
    EXPECT_EQ(percentile(500, samples), 30);
}

// catches: reading past the end
TEST(PercentileTest, ThousandIsTheMaximum) {
    const std::vector<std::int64_t> samples{10, 20, 30, 40, 50, 60, 70};
    EXPECT_EQ(percentile(1000, samples), 70);
}

// catches: dividing by 100 or 10000, i.e. per cent or basis points
TEST(PercentileTest, UsesPerMille) {
    std::vector<std::int64_t> samples;
    for (std::int64_t i = 1; i <= 1000; ++i) samples.push_back(i);
    EXPECT_EQ(percentile(1, samples), 1);
    EXPECT_EQ(percentile(500, samples), 500);
    EXPECT_EQ(percentile(990, samples), 990);
    EXPECT_EQ(percentile(999, samples), 999);
}

}  // namespace
}  // namespace orderbook::bench