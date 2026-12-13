#include "refs.h"

#include <gtest/gtest.h>

#include <string>
#include <vector>

namespace exercises {
namespace {
TEST(RefsTest, ScaleBy2DoublesEveryElement) {
    std::vector<double> v{1.0, 2.0, 3.0}, w{2.0, 4.0, 6.0};
    scale(v, 2.0);
    EXPECT_EQ(v, w);
}
TEST(RefsTest, EmptyVectorSumsToZero) {
    std::vector<double> v{};
    EXPECT_DOUBLE_EQ(sum(v), 0.0);
}
TEST(RefsTest, SumCalculatesTheSumOfAllElements) {
    std::vector<double> v{1.0, 2.0, 3.0};
    EXPECT_DOUBLE_EQ(sum(v), 6.0);
}
TEST(RefsTest, LongerReturnsSameObjectAsLongerArgument) {
    std::string s1{"Hello"}, s2{"Hi"};
    EXPECT_EQ(&longer(s1, s2), &s1);
    EXPECT_EQ(&longer(s2, s1), &s1);
}
TEST(RefsTest, LongerReturnsFirstObjectOnTie) {
    std::string s1{"Hello"}, s2{"Color"};
    EXPECT_EQ(&longer(s1, s2), &s1);
}
}  // namespace
}  // namespace exercises