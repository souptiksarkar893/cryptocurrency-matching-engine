cmake_minimum_required(VERSION 3.15)
project(CryptoMatchingEngine VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Compiler flags for performance and warnings
if(MSVC)
    add_compile_options(/W4 /O2 /GL)
    add_link_options(/LTCG)
else()
    add_compile_options(-Wall -Wextra -O3 -march=native)
endif()

# Include directories
include_directories(${CMAKE_SOURCE_DIR}/include)

# Find required packages
find_package(Threads REQUIRED)

# Option to build tests
option(BUILD_TESTS "Build unit tests" ON)

# Source files
set(ENGINE_SOURCES
    src/Order.cpp
    src/OrderBook.cpp
    src/MatchingEngine.cpp
    src/TradeExecutionReporter.cpp
    src/WebSocketServer.cpp
    src/Logger.cpp
)

# Main library
add_library(matching_engine_lib STATIC ${ENGINE_SOURCES})
target_include_directories(matching_engine_lib PUBLIC include)
target_link_libraries(matching_engine_lib Threads::Threads)

# Main executable
add_executable(matching_engine src/main.cpp)
target_link_libraries(matching_engine matching_engine_lib)

# Benchmark executable
add_executable(benchmark src/benchmark.cpp)
target_link_libraries(benchmark matching_engine_lib)

# Tests
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# Installation
install(TARGETS matching_engine DESTINATION bin)
install(DIRECTORY include/ DESTINATION include)
