cmake_minimum_required(VERSION 3.15)

# Create test executable
add_executable(matching_engine_tests
    test_order.cpp
    test_orderbook.cpp
    test_matching_engine.cpp
    test_integration.cpp
)

target_link_libraries(matching_engine_tests matching_engine_lib)

# Add tests
add_test(NAME OrderTests COMMAND matching_engine_tests order)
add_test(NAME OrderBookTests COMMAND matching_engine_tests orderbook)
add_test(NAME MatchingEngineTests COMMAND matching_engine_tests engine)
add_test(NAME IntegrationTests COMMAND matching_engine_tests integration)
