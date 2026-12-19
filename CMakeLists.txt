cmake_minimum_required(VERSION 3.16)
project(yase LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

add_compile_options(-Wall -Wextra -Wpedantic)

# ---- The storage engine library (everything in src/) ----
add_library(yase
  src/memtable.cc
  src/wal.cc
  src/sstable.cc
  src/engine.cc
)
target_include_directories(yase PUBLIC include)

# ---- Third-party: GoogleTest + Google Benchmark (downloaded automatically) ----
include(FetchContent)
set(BENCHMARK_ENABLE_TESTING OFF CACHE BOOL "" FORCE)
set(BENCHMARK_ENABLE_GTEST_TESTS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip)
FetchContent_Declare(benchmark
  URL https://github.com/google/benchmark/archive/refs/tags/v1.8.3.zip)
FetchContent_MakeAvailable(googletest benchmark)

# ---- Tests: one executable per module so you can work on one at a time ----
enable_testing()
include(GoogleTest)
foreach(module memtable wal sstable engine)
  add_executable(${module}_test tests/${module}_test.cc)
  target_link_libraries(${module}_test PRIVATE yase GTest::gtest_main)
  gtest_discover_tests(${module}_test)
endforeach()

# ---- Benchmarks ----
add_executable(engine_bench benchmarks/engine_bench.cc)
target_link_libraries(engine_bench PRIVATE yase benchmark::benchmark_main)
