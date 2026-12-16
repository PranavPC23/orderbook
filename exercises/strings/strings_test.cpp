#include <gtest/gtest.h>

#include <string>
#include <type_traits>

#include "string_utils.h"

namespace exercises {
namespace {
TEST(TrimTest, ReturnsEmptyViewForAllSpaces) {
    EXPECT_EQ(
        trim(" "),
        "");  // implementation that removes just a single whitespace would also pass this test
    EXPECT_EQ(trim("           "), "");  // Hence added a second check of similar type
}
// new: catches a trim that reads s[0] / s.back() without checking empty()
TEST(TrimTest, ReturnsEmptyViewForEmptyInput) { EXPECT_EQ(trim(""), ""); }
TEST(TrimTest, DeletesLeadingWhitespaces) { EXPECT_EQ(trim("   Hello"), "Hello"); }
TEST(TrimTest, DeletesTrailingWhitespaces) { EXPECT_EQ(trim("Hello      "), "Hello"); }
TEST(TrimTest, DeletesBothLeadingAndTrailingWhitespaces) {
    EXPECT_EQ(trim("        Hello      "), "Hello");
}
// new: catches a trim that stops at the first space after the text
TEST(TrimTest, KeepsInnerWhitespaces) { EXPECT_EQ(trim("  a b  "), "a b"); }
// new: catches a trim that builds a new string and returns a (dangling) view of it
TEST(TrimTest, ReturnsViewIntoInput) {
    std::string_view s{"  ab "};
    EXPECT_EQ(static_cast<const void*>(trim(s).data()), static_cast<const void*>(s.data() + 2));
}

TEST(SplitTest, SeparatesTheStringAtDelimiter) {
    std::string_view line{"A,B, C"};
    std::vector<std::string_view> pieces = split(line, ',');
    EXPECT_EQ(pieces, (std::vector<std::string_view>{"A", "B", " C"}));
    ASSERT_EQ(pieces.size(), 3u);
    EXPECT_EQ(static_cast<const void*>(pieces[0].data()), static_cast<const void*>(line.data()));
    EXPECT_EQ(static_cast<const void*>(pieces[1].data()),
              static_cast<const void*>(line.data() + 2));
    EXPECT_EQ(static_cast<const void*>(pieces[2].data()),
              static_cast<const void*>(line.data() + 4));
}
TEST(SplitTest, GeneratesEmptyStringsForConsecutiveDelimiters) {
    std::string_view line{"A---B-"};
    std::vector<std::string_view> pieces = split(line, '-');
    EXPECT_EQ(pieces, (std::vector<std::string_view>{"A", "", "", "B", ""}));
}
// new: documents the empty-input decision (see strings.h)
TEST(SplitTest, ReturnsOneEmptyPieceForEmptyInput) {
    EXPECT_EQ(split("", ','), (std::vector<std::string_view>{""}));
}

// new: makes "Owning" in the test name true (fails to compile if it returns a view)
static_assert(std::is_same_v<decltype(to_upper_copy("")), std::string>);

TEST(ToUpperCopyTest, ReturnsAnOwningCapitalisedString) {
    std::string_view s{"abcdef"};
    EXPECT_EQ(to_upper_copy(s), "ABCDEF");
}
TEST(ToUpperCopyTest, ReturnsAnOwningCopyOfTheStringForCapitalString) {
    std::string_view s{"ABC"};
    EXPECT_EQ(to_upper_copy(s), "ABC");
}
// new: catches subtracting 32 from every char
TEST(ToUpperCopyTest, LeavesDigitsAndSymbolsUnchanged) { EXPECT_EQ(to_upper_copy("a1-B"), "A1-B"); }

}  // namespace
}  // namespace exercises