cmake_minimum_required(VERSION 3.20)
project(orderbook LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(ENABLE_SANITIZERS "Build with ASan + UBSan" OFF)
if(ENABLE_SANITIZERS)
  add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
  add_link_options(-fsanitize=address,undefined)
endif()

add_library(orderbook src/side.cpp src/order.cpp src/order_book.cpp src/replay.cpp)
target_include_directories(orderbook PUBLIC include)
target_compile_options(orderbook PRIVATE -Wall -Wextra -Wpedantic -Werror)

add_executable(replay apps/replay.cpp)
target_link_libraries(replay PRIVATE orderbook)
target_compile_options(replay PRIVATE -Wall -Wextra -Wpedantic -Werror)

enable_testing()
find_package(GTest REQUIRED)

add_subdirectory(tests)

add_subdirectory(exercises)

add_subdirectory(bench)