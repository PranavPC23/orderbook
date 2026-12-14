#include "pointers.h"

#include <gtest/gtest.h>

#include <limits>
#include <optional>
#include <vector>

namespace exercises {
namespace {
TEST(PointersTest, FindFirstAboveReturnsPointerToFirstElementAboveThreshold) {
    std::vector<double> v{1.0, 2.0, 3.0, 4.0};
    double threshold = 2.0;
    EXPECT_EQ(find_first_above(v, threshold), &v[2]);
}
TEST(PointersTest, FindFirstAboveReturnsNullptrForEmptyVector) {
    std::vector<double> v{};
    double threshold = std::numeric_limits<double>::lowest();
    EXPECT_EQ(find_first_above(v, threshold), nullptr);
}
TEST(PointersTest, FindFirstAboveReturnsNullptrWhenNothingMatches) {
    std::vector<double> v{1.0, 2.0, 3.0};
    double threshold = 4.0;
    EXPECT_EQ(find_first_above(v, threshold), nullptr);
}
TEST(PointersTest, SafeDivideWithZeroReturnsFalseAndQuotientUnchanged) {
    int numerator = 5;
    int denominator = 0;
    int quotient = 5;
    EXPECT_FALSE(safe_divide(numerator, denominator, quotient));
    EXPECT_EQ(quotient, 5);
}
TEST(PointersTest, SafeDivideWithValidArgumentsReturnsTrueAndChangesQuotientInPlace) {
    int numerator = 5;
    int denominator = 2;
    int quotient = 5;
    EXPECT_TRUE(safe_divide(numerator, denominator, quotient));
    EXPECT_EQ(quotient, 2);
}
TEST(PointersTest, OptionalDivideWithZeroReturnsNullopt) {
    int numerator = 5;
    int denominator = 0;
    EXPECT_EQ(divide(numerator, denominator), std::nullopt);
}
TEST(PointersTest, OptionalDivideWithValidArgumentsReturnsQuotient) {
    int numerator = 5;
    int denominator = 2;
    EXPECT_EQ(divide(numerator, denominator), 2);
}
TEST(PointersTest, ResetIfPresentSetsToZeroIfPresent) {
    int val = 5;
    reset_if_present(&val);
    EXPECT_EQ(val, 0);
}
TEST(PointersTest, ResetIfPresentDoesNothingForNullptr) {
    reset_if_present(nullptr);  // passes if this doesn't crash
}
}  // namespace
}  // namespace exercises