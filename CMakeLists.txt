cmake_minimum_required(VERSION 3.24)
project(tinyexchange LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Optimized unless asked otherwise, so speed results are never from a slow build.
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# Extra checks that catch memory mistakes while the tests run. They slow the program down.
option(SANITIZE "Build with address and undefined-behavior checks" OFF)
if(SANITIZE)
  add_compile_options(-fsanitize=address,undefined -fno-sanitize-recover=all)
  add_link_options(-fsanitize=address,undefined)
endif()

add_library(exchange src/order_book.cpp src/order_generator.cpp src/speed_test.cpp
            src/order_file.cpp src/demo.cpp)
target_include_directories(exchange PUBLIC src)
add_executable(tinyexchange src/main.cpp)
target_link_libraries(tinyexchange PRIVATE exchange)
foreach(name exchange tinyexchange)
  target_compile_options(${name} PRIVATE -Wall -Wextra -Wpedantic -Werror)
endforeach()

include(FetchContent)
FetchContent_Declare(
  googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG 063de7e9578f82b369302001269680b4b1553359 # v1.18.0
)
FetchContent_MakeAvailable(googletest)

enable_testing()
include(GoogleTest)
foreach(name order_book_test random_orders_test order_generator_test
             order_file_test)
  add_executable(${name} tests/${name}.cpp)
  target_link_libraries(${name} PRIVATE exchange GTest::gtest_main)
  gtest_discover_tests(${name})
endforeach()

# Plays the demo file from start to finish, as a user would.
add_test(NAME demo COMMAND tinyexchange demo ${CMAKE_SOURCE_DIR}/demo/orders.txt --no-pause)
set_tests_properties(demo PROPERTIES PASS_REGULAR_EXPRESSION
                     "TRADE  30 shares at 99.80 with order 4.*orders per second")
