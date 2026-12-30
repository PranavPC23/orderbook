#include "dyn_array.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <limits>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

// The groups go from the bottom up. Each group may use only what the groups
// above it have already tested, so there is no circular reasoning:
//   1. Constructor   uses size() and const [] (something has to do the reading)
//   2. Size          uses the constructor
//   3. Index         uses the constructor
//   4. At            uses the constructor and []
//   5. Iterator      uses the constructor and []
//   6. PushBack      uses 1-3
//   7. Reserve       uses 1-3, push_back; begin() to see the address
//   8. Exception     uses all of the above
// If several groups fail, fix the lowest number first.

// tests have been written for int (representative of stack allocations)
// and std::string for the heap allocation objects

namespace {

// ---------- Helpers ----------

// Every element in order, read with size() and const [] only. Comparing this
// with an expected vector checks the size and every single element.
template <typename T>
std::vector<T> contents(const DynArray<T>& a) {
    std::vector<T> out;
    for (std::size_t i = 0; i < a.size(); ++i) out.push_back(a[i]);
    return out;
}

// Longer than the small-string buffer, so each one owns heap memory and ASan
// can see mistakes with it.
std::string long_string(char c) { return std::string(40, c); }

// ---------- Compile-time checks ----------

static_assert(!std::is_copy_constructible_v<DynArray<int>>);
static_assert(!std::is_copy_assignable_v<DynArray<int>>);
// catches: a missing `explicit` (a number silently turning into an array)
static_assert(!std::is_convertible_v<std::size_t, DynArray<int>>);

// catches: a const version that gives write access
static_assert(std::is_same_v<decltype(std::declval<DynArray<int>&>()[0]), int&>);
static_assert(std::is_same_v<decltype(std::declval<const DynArray<int>&>()[0]), const int&>);
static_assert(std::is_same_v<decltype(std::declval<DynArray<int>&>().at(0)), int&>);
static_assert(std::is_same_v<decltype(std::declval<const DynArray<int>&>().at(0)), const int&>);
static_assert(std::is_same_v<decltype(std::declval<DynArray<int>&>().begin()), int*>);
static_assert(std::is_same_v<decltype(std::declval<const DynArray<int>&>().begin()), const int*>);
static_assert(std::is_same_v<decltype(std::declval<DynArray<int>&>().end()), int*>);
static_assert(std::is_same_v<decltype(std::declval<const DynArray<int>&>().end()), const int*>);

// ---------- 1. Constructor ----------

TEST(DynArrayConstructorTest, DefaultIsEmpty) {
    const DynArray<int> a;
    EXPECT_EQ(contents(a), std::vector<int>{});
}

// catches: new T[n] without {}, which leaves ints as garbage
TEST(DynArrayConstructorTest, WithoutAValueElementsAreZero) {
    const DynArray<int> one(1);
    EXPECT_EQ(contents(one), (std::vector<int>{0}));
    const DynArray<int> three(3);
    EXPECT_EQ(contents(three), (std::vector<int>{0, 0, 0}));
}

// catches: ignoring the value; filling only the first element
TEST(DynArrayConstructorTest, FillsEveryElementWithTheValue) {
    const DynArray<int> one(1, 7);
    EXPECT_EQ(contents(one), (std::vector<int>{7}));
    const DynArray<int> three(3, 7);
    EXPECT_EQ(contents(three), (std::vector<int>{7, 7, 7}));
}

// catches: delete instead of delete[], a missing destructor (ASan build)
TEST(DynArrayConstructorTest, WorksWithStrings) {
    const std::string s = long_string('a');
    const DynArray<std::string> empty_strings(2);
    EXPECT_EQ(contents(empty_strings), (std::vector<std::string>{"", ""}));
    const DynArray<std::string> filled(3, s);
    EXPECT_EQ(contents(filled), (std::vector<std::string>{s, s, s}));
}

// ---------- 2. size, capacity, empty ----------

TEST(DynArraySizeTest, SizeCountsTheElements) {
    EXPECT_EQ(DynArray<int>().size(), 0u);
    EXPECT_EQ(DynArray<int>(1).size(), 1u);
    EXPECT_EQ(DynArray<int>(5).size(), 5u);
}

TEST(DynArraySizeTest, EmptyOnlyWhenThereAreNoElements) {
    EXPECT_TRUE(DynArray<int>().empty());
    EXPECT_TRUE(DynArray<int>(0).empty());
    EXPECT_FALSE(DynArray<int>(1).empty());
    EXPECT_FALSE(DynArray<int>(5).empty());
}

// catches: forgetting to set capacity_ in the n-elements constructor
TEST(DynArraySizeTest, CapacityIsNeverBelowSize) {
    EXPECT_GE(DynArray<int>(1).capacity(), 1u);
    EXPECT_GE(DynArray<int>(5).capacity(), 5u);
}

// Invariant: capacity 0 <=> data_ is null. begin() is the only way to see data_.
// catches: new T[0], which is legal and returns a non-null pointer
TEST(DynArraySizeTest, NoElementsMeansNoAllocation) {
    const DynArray<int> by_default;
    EXPECT_EQ(by_default.capacity(), 0u);
    EXPECT_EQ(by_default.begin(), nullptr);
    const DynArray<int> zero(0);
    EXPECT_EQ(zero.capacity(), 0u);
    EXPECT_EQ(zero.begin(), nullptr);
}

// ---------- 3. operator[] ----------

// Out-of-range [] is not tested: it is undefined behaviour, so there is no
// result to expect.

// catches: returning a copy; every index reaching the same element
TEST(DynArrayIndexTest, WritesReachExactlyTheChosenElement) {
    DynArray<int> a(4);
    a[2] = 30;
    EXPECT_EQ(contents(a), (std::vector<int>{0, 0, 30, 0}));
    a[0] = 10;
    a[1] = 20;
    a[3] = 40;
    EXPECT_EQ(contents(a), (std::vector<int>{10, 20, 30, 40}));
}

TEST(DynArrayIndexTest, NonConstReadsTheSameElementsAsConst) {
    DynArray<int> a(3);
    for (std::size_t i = 0; i < 3; ++i) a[i] = static_cast<int>(i) + 1;
    const DynArray<int>& view = a;
    for (std::size_t i = 0; i < 3; ++i) EXPECT_EQ(&a[i], &view[i]) << "index " << i;
}

// ---------- 4. at ----------

TEST(DynArrayAtTest, ReachesTheSameElementsAsIndexing) {
    DynArray<int> a(3);
    const DynArray<int>& view = a;
    for (std::size_t i = 0; i < 3; ++i) {
        EXPECT_EQ(&a.at(i), &a[i]) << "index " << i;
        EXPECT_EQ(&view.at(i), &a[i]) << "index " << i;
    }
    a.at(1) = 5;
    EXPECT_EQ(contents(a), (std::vector<int>{0, 5, 0}));
}

// catches: > instead of >= (index == size); a check in only one of the two versions
TEST(DynArrayAtTest, ThrowsOutOfRange) {
    DynArray<int> a(3, 7);
    const DynArray<int>& view = a;
    const std::size_t huge = std::numeric_limits<std::size_t>::max();
    for (const std::size_t i : {std::size_t{3}, std::size_t{4}, huge}) {
        EXPECT_THROW(a.at(i), std::out_of_range) << "index " << i;
        EXPECT_THROW(view.at(i), std::out_of_range) << "index " << i;
    }
    EXPECT_EQ(contents(a), (std::vector<int>{7, 7, 7}));
}

TEST(DynArrayAtTest, ThrowsOnAnEmptyArray) {
    DynArray<int> a;
    EXPECT_THROW(a.at(0), std::out_of_range);
}

// ---------- 5. begin, end ----------

TEST(DynArrayIteratorTest, RangeForVisitsEveryElementInOrder) {
    DynArray<int> a(4);
    for (std::size_t i = 0; i < 4; ++i) a[i] = static_cast<int>(i) * 10;

    std::vector<int> seen;
    for (int x : a) seen.push_back(x);
    EXPECT_EQ(seen, (std::vector<int>{0, 10, 20, 30}));

    const DynArray<int>& view = a;
    std::vector<int> seen_const;
    for (int x : view) seen_const.push_back(x);
    EXPECT_EQ(seen_const, (std::vector<int>{0, 10, 20, 30}));
}

TEST(DynArrayIteratorTest, RangeForCanModifyEveryElement) {
    DynArray<int> a(3, 1);
    for (int& x : a) x += 4;
    EXPECT_EQ(contents(a), (std::vector<int>{5, 5, 5}));
}

TEST(DynArrayIteratorTest, EmptyArrayHasNothingToVisit) {
    DynArray<int> a;
    EXPECT_EQ(a.begin(), a.end());
    for (int x : a) FAIL() << "visited " << x;
}

TEST(DynArrayIteratorTest, WritesThroughBeginAndEnd) {
    DynArray<int> a(4);
    *a.begin() = 10;  // first element
    *(a.begin() + 1) = 20;
    *(a.end() - 1) = 40;  // last element: end() points one past it
    EXPECT_EQ(contents(a), (std::vector<int>{10, 20, 0, 40}));
}
// ---------- 6. push_back ----------

// Compares every element after every push, across several growths.
// catches: 2 * 0 == 0; elements lost or shifted while growing
TEST(DynArrayPushBackTest, KeepsEveryElementAfterEveryPush) {
    DynArray<int> a;
    std::vector<int> expected;
    for (int i = 0; i < 100; ++i) {
        a.push_back(i * 3);
        expected.push_back(i * 3);
        ASSERT_EQ(contents(a), expected) << "after push number " << i + 1;
    }
}

// catches: growing by one each time, which makes n pushes O(n^2)
TEST(DynArrayPushBackTest, CapacityDoubles) {
    DynArray<int> a;
    std::vector<std::size_t> capacities;
    for (int i = 0; i < 9; ++i) {
        a.push_back(i);
        EXPECT_EQ(a.size(), static_cast<std::size_t>(i) + 1);
        capacities.push_back(a.capacity());
    }
    EXPECT_EQ(capacities, (std::vector<std::size_t>{1, 2, 4, 4, 8, 8, 8, 8, 16}));
}

TEST(DynArrayPushBackTest, WorksAfterTheSizedConstructor) {
    DynArray<int> a(3, 7);
    a.push_back(8);
    EXPECT_EQ(contents(a), (std::vector<int>{7, 7, 7, 8}));
}

// catches: end() returning data_ + capacity_ (5 elements, room for 8)
TEST(DynArrayPushBackTest, RangeForStopsAtSizeNotCapacity) {
    DynArray<int> a;
    for (int i = 1; i <= 5; ++i) a.push_back(i);
    ASSERT_LT(a.size(), a.capacity());
    std::vector<int> seen;
    for (int x : a) seen.push_back(x);
    EXPECT_EQ(seen, (std::vector<int>{1, 2, 3, 4, 5}));

    const DynArray<int>& view = a;
    std::vector<int> seen_const;
    for (int x : view) seen_const.push_back(x);
    EXPECT_EQ(seen_const, (std::vector<int>{1, 2, 3, 4, 5}));
}

// The argument is a reference into the block that growing frees.
// catches: freeing the old block before copying the new value (ASan build)
TEST(DynArrayPushBackTest, OwnElementWhileFull) {
    const std::string s = long_string('a');
    const std::string t = long_string('b');
    DynArray<std::string> a;
    a.push_back(s);
    a.push_back(t);
    ASSERT_EQ(a.size(), a.capacity());
    a.push_back(a[0]);
    EXPECT_EQ(contents(a), (std::vector<std::string>{s, t, s}));
}

TEST(DynArrayPushBackTest, OwnElementWithRoomLeft) {
    const std::string s = long_string('a');
    const std::string t = long_string('b');
    const std::string u = long_string('c');
    DynArray<std::string> a;
    a.push_back(s);
    a.push_back(t);
    a.push_back(u);
    ASSERT_LT(a.size(), a.capacity());
    a.push_back(a[0]);
    EXPECT_EQ(contents(a), (std::vector<std::string>{s, t, u, s}));
}

// ---------- 7. reserve ----------

TEST(DynArrayReserveTest, MakesRoomAndKeepsEveryElement) {
    DynArray<int> a;
    for (int i = 1; i <= 3; ++i) a.push_back(i);
    a.reserve(10);
    EXPECT_GE(a.capacity(), 10u);
    EXPECT_EQ(contents(a), (std::vector<int>{1, 2, 3}));
}

TEST(DynArrayReserveTest, WorksOnAnEmptyArray) {
    DynArray<int> a;
    a.reserve(4);
    EXPECT_GE(a.capacity(), 4u);
    EXPECT_TRUE(a.empty());
    a.push_back(5);
    EXPECT_EQ(contents(a), (std::vector<int>{5}));
}

// catches: throwing, shrinking or reallocating when there is already enough room
TEST(DynArrayReserveTest, SameOrSmallerDoesNothing) {
    DynArray<int> a;
    for (int i = 1; i <= 5; ++i) a.push_back(i);
    const std::size_t capacity = a.capacity();
    const int* const block = a.begin();
    // the same, between size and capacity, equal to size, below size, zero
    for (const std::size_t n :
         {capacity, std::size_t{6}, std::size_t{5}, std::size_t{2}, std::size_t{0}}) {
        EXPECT_NO_THROW(a.reserve(n)) << "reserve " << n;
        EXPECT_EQ(a.capacity(), capacity) << "reserve " << n;
        EXPECT_EQ(a.begin(), block) << "reserve " << n;
        EXPECT_EQ(contents(a), (std::vector<int>{1, 2, 3, 4, 5})) << "reserve " << n;
    }
}

// catches: a reserve that changes capacity_ but doesn't prevent later growth
TEST(DynArrayReserveTest, PushesIntoReservedRoomDoNotReallocate) {
    DynArray<int> a;
    a.push_back(0);
    a.reserve(10);
    const int* const block = a.begin();
    std::vector<int> expected{0};
    for (int i = 1; i < 10; ++i) {
        a.push_back(i);
        expected.push_back(i);
        EXPECT_EQ(a.begin(), block) << "after push of " << i;
    }
    EXPECT_EQ(contents(a), expected);
}

// ---------- 8. Copies that throw ----------

// Copying throws once `copies_left` copies have succeeded; -1 means never.
// `alive` counts the objects that exist, so a leaked block shows up even
// without ASan.
struct ThrowingCopy {
    inline static int copies_left = -1;
    inline static int alive = 0;

    int value{0};

    ThrowingCopy() { ++alive; }
    explicit ThrowingCopy(int v) : value(v) { ++alive; }
    ThrowingCopy(const ThrowingCopy& other) : value(other.value) {
        use_one_copy();
        ++alive;
    }
    ThrowingCopy& operator=(const ThrowingCopy& other) {
        use_one_copy();
        value = other.value;
        return *this;
    }
    ~ThrowingCopy() { --alive; }

    static void use_one_copy() {
        if (copies_left == 0) throw std::runtime_error("copy failed");
        if (copies_left > 0) --copies_left;
    }
};

std::vector<int> values(const DynArray<ThrowingCopy>& a) {
    std::vector<int> out;
    for (std::size_t i = 0; i < a.size(); ++i) out.push_back(a[i].value);
    return out;
}

class DynArrayExceptionTest : public testing::Test {
   protected:
    void SetUp() override {
        ThrowingCopy::copies_left = -1;
        ThrowingCopy::alive = 0;
    }
    void TearDown() override {
        ThrowingCopy::copies_left = -1;
        EXPECT_EQ(ThrowingCopy::alive, 0) << "some elements were never destroyed";
    }
};

// ~DynArray doesn't run when the constructor throws.
// catches: filling the block while only the raw data_ points to it
TEST_F(DynArrayExceptionTest, SizedConstructorDoesNotLeak) {
    const ThrowingCopy value(7);
    for (int succeed = 0; succeed < 3; ++succeed) {
        ThrowingCopy::copies_left = succeed;
        EXPECT_THROW(DynArray<ThrowingCopy>(3, value), std::runtime_error);
        EXPECT_EQ(ThrowingCopy::alive, 1) << "only `value`; failed after " << succeed;
    }
}

// 4 elements, full. Growing makes 5 copies; each one gets its turn to fail.
// catches: changing data_, size_ or capacity_ too early; leaking the new block
TEST_F(DynArrayExceptionTest, FailedGrowthLeavesTheArrayUnchanged) {
    DynArray<ThrowingCopy> a;
    for (int i = 1; i <= 4; ++i) a.push_back(ThrowingCopy(i));
    ASSERT_EQ(a.size(), a.capacity());
    const ThrowingCopy* const block = a.begin();
    const int alive = ThrowingCopy::alive;

    for (int succeed = 0; succeed < 5; ++succeed) {
        ThrowingCopy::copies_left = succeed;
        EXPECT_THROW(a.push_back(ThrowingCopy(5)), std::runtime_error);
        EXPECT_EQ(values(a), (std::vector<int>{1, 2, 3, 4})) << "failed after " << succeed;
        EXPECT_EQ(a.capacity(), 4u) << "failed after " << succeed;
        EXPECT_EQ(a.begin(), block) << "failed after " << succeed;
        EXPECT_EQ(ThrowingCopy::alive, alive) << "failed after " << succeed;
    }

    ThrowingCopy::copies_left = -1;
    a.push_back(ThrowingCopy(5));  // still usable
    EXPECT_EQ(values(a), (std::vector<int>{1, 2, 3, 4, 5}));
}

// catches: ++size_ before the copy
TEST_F(DynArrayExceptionTest, FailedPushWithRoomLeavesTheArrayUnchanged) {
    DynArray<ThrowingCopy> a;
    for (int i = 1; i <= 3; ++i) a.push_back(ThrowingCopy(i));
    ASSERT_LT(a.size(), a.capacity());
    ThrowingCopy::copies_left = 0;
    EXPECT_THROW(a.push_back(ThrowingCopy(4)), std::runtime_error);
    EXPECT_EQ(values(a), (std::vector<int>{1, 2, 3}));
    EXPECT_EQ(a.capacity(), 4u);
}

TEST_F(DynArrayExceptionTest, FailedReserveLeavesTheArrayUnchanged) {
    DynArray<ThrowingCopy> a;
    for (int i = 1; i <= 3; ++i) a.push_back(ThrowingCopy(i));
    const std::size_t capacity = a.capacity();
    const ThrowingCopy* const block = a.begin();
    const int alive = ThrowingCopy::alive;
    for (int succeed = 0; succeed < 3; ++succeed) {
        ThrowingCopy::copies_left = succeed;
        EXPECT_THROW(a.reserve(10), std::runtime_error);
        EXPECT_EQ(values(a), (std::vector<int>{1, 2, 3})) << "failed after " << succeed;
        EXPECT_EQ(a.capacity(), capacity) << "failed after " << succeed;
        EXPECT_EQ(a.begin(), block) << "failed after " << succeed;
        EXPECT_EQ(ThrowingCopy::alive, alive) << "failed after " << succeed;
    }
}

}  // namespace