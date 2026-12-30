include(GoogleTest)

# Header-only: a template's code must be visible wherever it is used.
add_library(dyn_array_lib INTERFACE)
target_include_directories(dyn_array_lib INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(dyn_array_tests dyn_array_test.cpp)
target_link_libraries(dyn_array_tests PRIVATE dyn_array_lib GTest::gtest_main)
target_compile_options(dyn_array_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
gtest_discover_tests(dyn_array_tests)