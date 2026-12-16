include(GoogleTest)

add_library(strings_lib string_utils.cpp order_type.cpp)
target_include_directories(strings_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_options(strings_lib PRIVATE -Wall -Wextra -Wpedantic -Werror)

add_executable(strings_tests strings_test.cpp)
target_link_libraries(strings_tests PRIVATE strings_lib GTest::gtest_main)
target_compile_options(strings_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
gtest_discover_tests(strings_tests)

add_executable(order_type_tests order_type_test.cpp)
target_link_libraries(order_type_tests PRIVATE strings_lib GTest::gtest_main)
target_compile_options(order_type_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
gtest_discover_tests(order_type_tests)