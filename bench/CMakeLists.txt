include(GoogleTest)

add_executable(order_book_bench order_book_bench.cpp)
target_link_libraries(order_book_bench PRIVATE orderbook)
target_compile_options(order_book_bench PRIVATE -Wall -Wextra -Wpedantic -Werror)

add_executable(bench_tests latency_stats_test.cpp)
target_link_libraries(bench_tests PRIVATE GTest::gtest_main)
target_compile_options(bench_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
gtest_discover_tests(bench_tests)