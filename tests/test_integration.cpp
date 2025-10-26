#include "../include/MatchingEngine.hpp"
#include "../include/TradeExecutionReporter.hpp"
#include <iostream>
#include <cassert>
#include <thread>
#include <chrono>

using namespace MatchingEngine;

void testEndToEndTradingScenario() {
    std::cout << "Testing end-to-end trading scenario..." << std::endl;
    
    Engine engine;
    engine.setMakerFeeRate(0.001);
    engine.setTakerFeeRate(0.002);
    
    // Build order book
    engine.submitOrder("BTC-USDT", OrderType::LIMIT, Side::BUY, 1.0, 48000.0);
    engine.submitOrder("BTC-USDT", OrderType::LIMIT, Side::BUY, 2.0, 49000.0);
    engine.submitOrder("BTC-USDT", OrderType::LIMIT, Side::SELL, 1.5, 51000.0);
    engine.submitOrder("BTC-USDT", OrderType::LIMIT, Side::SELL, 1.0, 52000.0);
    
    // Verify BBO
    BBO bbo = engine.getBBO("BTC-USDT");
    assert(bbo.bestBid.value() == 49000.0);
    assert(bbo.bestAsk.value() == 51000.0);
    
    // Execute trades
    auto result = engine.submitOrder("BTC-USDT", OrderType::MARKET, Side::BUY, 2.0);
    assert(result.success);
    assert(result.filledQuantity == 2.0);
    
    // Check trades
    auto trades = engine.getRecentTrades(5);
    assert(trades.size() >= 1);
    
    for (const auto& trade : trades) {
        assert(trade.makerFee > 0.0);
        assert(trade.takerFee > 0.0);
    }
    
    std::cout << "  ✓ End-to-end scenario test passed" << std::endl;
}

void testMultipleSymbols() {
    std::cout << "Testing multiple trading symbols..." << std::endl;
    
    Engine engine;
    
    // Trade BTC-USDT
    engine.submitOrder("BTC-USDT", OrderType::LIMIT, Side::BUY, 1.0, 50000.0);
    engine.submitOrder("BTC-USDT", OrderType::LIMIT, Side::SELL, 1.0, 51000.0);
    
    // Trade ETH-USDT
    engine.submitOrder("ETH-USDT", OrderType::LIMIT, Side::BUY, 10.0, 3000.0);
    engine.submitOrder("ETH-USDT", OrderType::LIMIT, Side::SELL, 10.0, 3100.0);
    
    // Verify separate order books
    BBO btcBBO = engine.getBBO("BTC-USDT");
    BBO ethBBO = engine.getBBO("ETH-USDT");
    
    assert(btcBBO.bestBid.value() == 50000.0);
    assert(ethBBO.bestBid.value() == 3000.0);
    
    // Execute on both
    engine.submitOrder("BTC-USDT", OrderType::MARKET, Side::BUY, 1.0);
    engine.submitOrder("ETH-USDT", OrderType::MARKET, Side::BUY, 10.0);
    
    assert(engine.getTotalTradesExecuted() == 2);
    
    std::cout << "  ✓ Multiple symbols test passed" << std::endl;
}

void testHighVolumeScenario() {
    std::cout << "Testing high-volume scenario..." << std::endl;
    
    Engine engine;
    
    // Add lots of liquidity
    for (int i = 0; i < 100; ++i) {
        engine.submitOrder("BTC-USDT", OrderType::LIMIT, Side::BUY, 0.1, 49000.0 + i);
        engine.submitOrder("BTC-USDT", OrderType::LIMIT, Side::SELL, 0.1, 51000.0 + i);
    }
    
    // Execute many market orders
    for (int i = 0; i < 50; ++i) {
        engine.submitOrder("BTC-USDT", OrderType::MARKET, Side::BUY, 0.05);
        engine.submitOrder("BTC-USDT", OrderType::MARKET, Side::SELL, 0.05);
    }
    
    assert(engine.getTotalOrdersProcessed() == 300);
    assert(engine.getTotalTradesExecuted() >= 50);
    
    std::cout << "  ✓ High-volume scenario test passed" << std::endl;
}

void testL2DataConsistency() {
    std::cout << "Testing L2 data consistency..." << std::endl;
    
    Engine engine;
    
    // Add orders
    engine.submitOrder("BTC-USDT", OrderType::LIMIT, Side::BUY, 1.0, 49000.0);
    engine.submitOrder("BTC-USDT", OrderType::LIMIT, Side::BUY, 2.0, 49000.0);
    engine.submitOrder("BTC-USDT", OrderType::LIMIT, Side::SELL, 1.5, 51000.0);
    
    L2MarketData l2 = engine.getL2Data("BTC-USDT", 10);
    
    assert(l2.symbol == "BTC-USDT");
    assert(!l2.timestamp.empty());
    assert(l2.bids.size() == 1);
    assert(l2.asks.size() == 1);
    
    // Check aggregation at price level
    assert(l2.bids[0].first == 49000.0);
    assert(l2.bids[0].second == 3.0);  // 1.0 + 2.0
    assert(l2.asks[0].first == 51000.0);
    assert(l2.asks[0].second == 1.5);
    
    std::cout << "  ✓ L2 data consistency test passed" << std::endl;
}

void testTradeCallbacks() {
    std::cout << "Testing trade callbacks..." << std::endl;
    
    Engine engine;
    
    int callbackCount = 0;
    TradeExecution lastTrade(0, "", 0, 0, Side::BUY, 0, 0);
    
    engine.subscribeToTrades([&](const TradeExecution& trade) {
        callbackCount++;
        lastTrade = trade;
    });
    
    // Add liquidity and execute
    engine.submitOrder("BTC-USDT", OrderType::LIMIT, Side::SELL, 1.0, 50000.0);
    engine.submitOrder("BTC-USDT", OrderType::MARKET, Side::BUY, 1.0);
    
    assert(callbackCount == 1);
    assert(lastTrade.symbol == "BTC-USDT");
    assert(lastTrade.price == 50000.0);
    assert(lastTrade.quantity == 1.0);
    
    std::cout << "  ✓ Trade callbacks test passed" << std::endl;
}

void testPartialFillScenario() {
    std::cout << "Testing partial fill scenario..." << std::endl;
    
    Engine engine;
    
    // Add small liquidity
    engine.submitOrder("BTC-USDT", OrderType::LIMIT, Side::SELL, 0.5, 50000.0);
    engine.submitOrder("BTC-USDT", OrderType::LIMIT, Side::SELL, 0.3, 50100.0);
    
    // Large market order
    auto result = engine.submitOrder("BTC-USDT", OrderType::MARKET, Side::BUY, 1.0);
    
    assert(result.filledQuantity == 0.8);  // 0.5 + 0.3
    assert(result.tradeIds.size() == 2);
    
    // Verify trades at correct prices
    auto trades = engine.getRecentTrades(2);
    assert(trades[0].price == 50000.0);
    assert(trades[0].quantity == 0.5);
    assert(trades[1].price == 50100.0);
    assert(trades[1].quantity == 0.3);
    
    std::cout << "  ✓ Partial fill scenario test passed" << std::endl;
}

void testConcurrentOperations() {
    std::cout << "Testing concurrent operations..." << std::endl;
    
    Engine engine;
    
    // Simulate concurrent order submission
    std::vector<std::thread> threads;
    
    for (int i = 0; i < 10; ++i) {
        threads.emplace_back([&engine, i]() {
            for (int j = 0; j < 10; ++j) {
                engine.submitOrder("BTC-USDT", OrderType::LIMIT,
                                  j % 2 == 0 ? Side::BUY : Side::SELL,
                                  0.1, 50000.0 + (i * 10 + j));
            }
        });
    }
    
    for (auto& thread : threads) {
        thread.join();
    }
    
    assert(engine.getTotalOrdersProcessed() == 100);
    
    std::cout << "  ✓ Concurrent operations test passed" << std::endl;
}

int main(int argc, char* argv[]) {
    if (argc > 1 && std::string(argv[1]) != "integration") {
        return 0;
    }
    
    std::cout << "\n=== Running Integration Tests ===" << std::endl;
    
    try {
        testEndToEndTradingScenario();
        testMultipleSymbols();
        testHighVolumeScenario();
        testL2DataConsistency();
        testTradeCallbacks();
        testPartialFillScenario();
        testConcurrentOperations();
        
        std::cout << "\n✓ All Integration tests passed!" << std::endl;
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "\n✗ Test failed: " << e.what() << std::endl;
        return 1;
    }
}
