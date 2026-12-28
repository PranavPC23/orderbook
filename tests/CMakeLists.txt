
add_executable(orderbook_tests order_test.cpp side_test.cpp order_book_test.cpp replay_test.cpp)
target_link_libraries(orderbook_tests PRIVATE orderbook GTest::gtest_main)
target_compile_options(orderbook_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)

include(GoogleTest)
gtest_discover_tests(orderbook_tests)