cmake_minimum_required(VERSION 3.20)
project(tick_to_trade LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_compile_options(
  -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion
  -Wnon-virtual-dtor -Wold-style-cast -Wcast-align -Wunused
  -Woverloaded-virtual -Wnull-dereference -Wdouble-promotion -Wformat=2
)

# --- itch library ---------------------------------------------------------
add_library(itch
  src/itch/parser.cpp
)
target_include_directories(itch PUBLIC src)

# --- lob library ----------------------------------------------------------
add_library(lob
  src/lob/book.cpp
)
target_include_directories(lob PUBLIC src)
target_link_libraries(lob PUBLIC itch)

# --- markout library ------------------------------------------------------
add_library(markout
  src/markout/markout.cpp
)
target_include_directories(markout PUBLIC src)
target_link_libraries(markout PUBLIC lob)

# --- parse_itch CLI -------------------------------------------------------
add_executable(parse_itch apps/parse_itch.cpp)
target_link_libraries(parse_itch PRIVATE itch)

# --- run_lob CLI ----------------------------------------------------------
add_executable(run_lob apps/run_lob.cpp)
target_link_libraries(run_lob PRIVATE markout)

# --- tests ----------------------------------------------------------------
option(T2T_BUILD_TESTS "Build unit tests" ON)
if(T2T_BUILD_TESTS)
  include(FetchContent)
  FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.14.0
  )
  set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(googletest)

  enable_testing()
  add_executable(itch_tests tests/itch_parser_test.cpp)
  target_link_libraries(itch_tests PRIVATE itch GTest::gtest_main)
  include(GoogleTest)
  gtest_discover_tests(itch_tests)

  add_executable(lob_tests tests/lob_book_test.cpp)
  target_link_libraries(lob_tests PRIVATE lob GTest::gtest_main)
  gtest_discover_tests(lob_tests)

  add_executable(markout_tests tests/markout_test.cpp)
  target_link_libraries(markout_tests PRIVATE markout GTest::gtest_main)
  gtest_discover_tests(markout_tests)
endif()
