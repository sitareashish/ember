cmake_minimum_required(VERSION 3.25)
project(ember LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Debug)
endif()

add_compile_options(-Wall -Wextra -Wpedantic)

include(FetchContent)
FetchContent_Declare(googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG release-1.14.0)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()
include_directories(${CMAKE_SOURCE_DIR}/include)

file(GLOB TEST_SOURCES tests/test_*.cpp)
add_executable(ember_tests ${TEST_SOURCES})
target_link_libraries(ember_tests GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(ember_tests)
