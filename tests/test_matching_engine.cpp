#include "../include/MatchingEngine.hpp"
#include <iostream>
#include <cassert>

using namespace MatchingEngine;

void testEngineCreation() {
    std::cout << "Testing engine creation..." << std::endl;
    
    Engine engine;
    assert(engine.getTotalOrdersProcessed() == 0);
    assert(engine.getTotalTradesExecuted() == 0);
    
    std::cout << "  ✓ Engine creation test passed" << std::endl;
}

void testMarketOrderExecution() {
    std::cout << "Testing market order execution..." << std::endl;
    
    Engine engine;
    
    // Add liquidity
    auto r1 = engine.submitOrder("BTC-USDT", OrderType::LIMIT, Side::SELL, 1.0, 50000.0);
    assert(r1.success);
    
    // Execute market buy
    auto r2 = engine.submitOrder("BTC-USDT", OrderType::MARKET, Side::BUY, 1.0);
    assert(r2.success);
    assert(r2.filledQuantity == 1.0);
    assert(r2.tradeIds.size() == 1);
    
    std::cout << "  ✓ Market order execution test passed" << std::endl;
}

void testLimitOrderMatching() {
    std::cout << "Testing limit order matching..." << std::endl;
    
    Engine engine;
    
    // Add resting sell order
    auto r1 = engine.submitOrder("BTC-USDT", OrderType::LIMIT, Side::SELL, 1.0, 50000.0);
    assert(r1.success);
    
    // Add marketable buy order (crosses the spread)
    auto r2 = engine.submitOrder("BTC-USDT", OrderType::LIMIT, Side::BUY, 1.0, 50500.0);
    assert(r2.success);
    assert(r2.filledQuantity == 1.0);
    assert(r2.tradeIds.size() == 1);
    
    // Trade should execute at maker's price (50000.0)
    auto trades = engine.getRecentTrades(1);
    assert(trades.size() == 1);
    assert(trades[0].price == 50000.0);
    
    std::cout << "  ✓ Limit order matching test passed" << std::endl;
}

void testIOCOrder() {
    std::cout << "Testing IOC order..." << std::endl;
    
    Engine engine;
    
    // Add partial liquidity
    engine.submitOrder("BTC-USDT", OrderType::LIMIT, Side::SELL, 0.5, 50000.0);
    
    // IOC order for 1.0 (only 0.5 available)
    auto result = engine.submitOrder("BTC-USDT", OrderType::IOC, Side::BUY, 1.0, 51000.0);
    assert(result.success);  // Partially filled is still success
    assert(result.filledQuantity == 0.5);
    
    // Remaining should not be on book
    BBO bbo = engine.getBBO("BTC-USDT");
    assert(!bbo.bestBid.has_value());  // No resting buy orders
    
    std::cout << "  ✓ IOC order test passed" << std::endl;
}

void testFOKOrder() {
    std::cout << "Testing FOK order..." << std::endl;
    
    Engine engine;
    
    // Add partial liquidity
    engine.submitOrder("BTC-USDT", OrderType::LIMIT, Side::SELL, 0.5, 50000.0);
    
    // FOK order for 1.0 (only 0.5 available) - should be canceled
    auto result = engine.submitOrder("BTC-USDT", OrderType::FOK, Side::BUY, 1.0, 51000.0);
    assert(!result.success);  // Cannot fill completely
    assert(result.filledQuantity == 0.0);  // Nothing filled
    
    // Add enough liquidity in a single order
    engine.submitOrder("BTC-USDT", OrderType::LIMIT, Side::SELL, 2.0, 49000.0);
    
    // FOK order that can be filled
    auto result2 = engine.submitOrder("BTC-USDT", OrderType::FOK, Side::BUY, 1.0, 51000.0);
    assert(result2.success);
    assert(result2.filledQuantity == 1.0);
    
    std::cout << "  ✓ FOK order test passed" << std::endl;
}

void testPriceTimePriority() {
    std::cout << "Testing price-time priority..." << std::endl;
    
    Engine engine;
    
    // Add orders at different prices
    auto r1 = engine.submitOrder("BTC-USDT", OrderType::LIMIT, Side::SELL, 1.0, 51000.0);
    auto r2 = engine.submitOrder("BTC-USDT", OrderType::LIMIT, Side::SELL, 1.0, 50000.0);
    auto r3 = engine.submitOrder("BTC-USDT", OrderType::LIMIT, Side::SELL, 1.0, 50000.0);
    
    // Market buy should match with best price first, then FIFO within price level
    auto r4 = engine.submitOrder("BTC-USDT", OrderType::MARKET, Side::BUY, 1.5);
    
    auto trades = engine.getRecentTrades(2);
    assert(trades.size() == 2);
    
    // First trade at 50000 with order r2
    assert(trades[0].price == 50000.0);
    assert(trades[0].makerOrderId == r2.orderId);
    
    // Second trade at 50000 with order r3
    assert(trades[1].price == 50000.0);
    assert(trades[1].makerOrderId == r3.orderId);
    
    std::cout << "  ✓ Price-time priority test passed" << std::endl;
}

void testOrderCancellation() {
    std::cout << "Testing order cancellation..." << std::endl;
    
    Engine engine;
    
    auto result = engine.submitOrder("BTC-USDT", OrderType::LIMIT, Side::BUY, 1.0, 49000.0);
    assert(result.success);
    
    bool canceled = engine.cancelOrder(result.orderId);
    assert(canceled);
    
    BBO bbo = engine.getBBO("BTC-USDT");
    assert(!bbo.bestBid.has_value());
    
    // Try to cancel again
    bool canceledAgain = engine.cancelOrder(result.orderId);
    assert(!canceledAgain);
    
    std::cout << "  ✓ Order cancellation test passed" << std::endl;
}

void testInternalTradeThroughPrevention() {
    std::cout << "Testing internal trade-through prevention..." << std::endl;
    
    Engine engine;
    
    // Create a spread
    engine.submitOrder("BTC-USDT", OrderType::LIMIT, Side::BUY, 1.0, 49000.0);
    engine.submitOrder("BTC-USDT", OrderType::LIMIT, Side::SELL, 1.0, 50000.0);
    
    // Aggressive buy order that crosses the spread
    auto result = engine.submitOrder("BTC-USDT", OrderType::LIMIT, Side::BUY, 0.5, 51000.0);
    
    // Should match at best ask (50000), not the order's limit (51000)
    auto trades = engine.getRecentTrades(1);
    assert(trades.size() == 1);
    assert(trades[0].price == 50000.0);  // Matched at maker's price
    
    std::cout << "  ✓ Trade-through prevention test passed" << std::endl;
}

int main(int argc, char* argv[]) {
    if (argc > 1 && std::string(argv[1]) != "engine") {
        return 0;
    }
    
    std::cout << "\n=== Running MatchingEngine Tests ===" << std::endl;
    
    try {
        testEngineCreation();
        testMarketOrderExecution();
        testLimitOrderMatching();
        testIOCOrder();
        testFOKOrder();
        testPriceTimePriority();
        testOrderCancellation();
        testInternalTradeThroughPrevention();
        
        std::cout << "\n✓ All MatchingEngine tests passed!" << std::endl;
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "\n✗ Test failed: " << e.what() << std::endl;
        return 1;
    }
}
