#include "../include/OrderBook.hpp"
#include <iostream>
#include <cassert>

using namespace MatchingEngine;

void testOrderBookCreation() {
    std::cout << "Testing order book creation..." << std::endl;
    
    OrderBook book("BTC-USDT");
    assert(book.getSymbol() == "BTC-USDT");
    assert(book.isEmpty());
    assert(book.getOrderCount() == 0);
    
    std::cout << "  ✓ Order book creation test passed" << std::endl;
}

void testAddRemoveOrders() {
    std::cout << "Testing add/remove orders..." << std::endl;
    
    OrderBook book("BTC-USDT");
    
    auto order1 = std::make_shared<Order>(1, "BTC-USDT", OrderType::LIMIT, Side::BUY, 1.0, 50000.0);
    auto order2 = std::make_shared<Order>(2, "BTC-USDT", OrderType::LIMIT, Side::SELL, 1.0, 51000.0);
    
    book.addOrder(order1);
    book.addOrder(order2);
    
    assert(book.getOrderCount() == 2);
    assert(!book.isEmpty());
    
    auto retrieved = book.getOrder(1);
    assert(retrieved != nullptr);
    assert(retrieved->getId() == 1);
    
    bool removed = book.removeOrder(1);
    assert(removed);
    assert(book.getOrderCount() == 1);
    
    std::cout << "  ✓ Add/remove orders test passed" << std::endl;
}

void testBBOCalculation() {
    std::cout << "Testing BBO calculation..." << std::endl;
    
    OrderBook book("BTC-USDT");
    
    // Empty book
    BBO emptyBBO = book.getBBO();
    assert(!emptyBBO.bestBid.has_value());
    assert(!emptyBBO.bestAsk.has_value());
    
    // Add orders
    book.addOrder(std::make_shared<Order>(1, "BTC-USDT", OrderType::LIMIT, Side::BUY, 1.0, 49000.0));
    book.addOrder(std::make_shared<Order>(2, "BTC-USDT", OrderType::LIMIT, Side::BUY, 2.0, 49500.0));
    book.addOrder(std::make_shared<Order>(3, "BTC-USDT", OrderType::LIMIT, Side::SELL, 1.5, 50500.0));
    book.addOrder(std::make_shared<Order>(4, "BTC-USDT", OrderType::LIMIT, Side::SELL, 1.0, 51000.0));
    
    BBO bbo = book.getBBO();
    assert(bbo.bestBid.has_value());
    assert(bbo.bestAsk.has_value());
    assert(bbo.bestBid.value() == 49500.0);  // Highest buy
    assert(bbo.bestAsk.value() == 50500.0);  // Lowest sell
    assert(bbo.bidQuantity.value() == 2.0);
    assert(bbo.askQuantity.value() == 1.5);
    
    std::cout << "  ✓ BBO calculation test passed" << std::endl;
}

void testL2MarketData() {
    std::cout << "Testing L2 market data..." << std::endl;
    
    OrderBook book("BTC-USDT");
    
    // Add multiple price levels
    for (int i = 0; i < 5; ++i) {
        book.addOrder(std::make_shared<Order>(i, "BTC-USDT", OrderType::LIMIT, 
                                              Side::BUY, 1.0, 49000.0 + i * 100));
        book.addOrder(std::make_shared<Order>(i + 100, "BTC-USDT", OrderType::LIMIT,
                                              Side::SELL, 1.0, 51000.0 + i * 100));
    }
    
    L2MarketData l2 = book.getL2Data(3);
    
    assert(l2.symbol == "BTC-USDT");
    assert(!l2.timestamp.empty());
    assert(l2.bids.size() <= 3);
    assert(l2.asks.size() <= 3);
    
    // Check bid ordering (descending)
    for (size_t i = 1; i < l2.bids.size(); ++i) {
        assert(l2.bids[i - 1].first > l2.bids[i].first);
    }
    
    // Check ask ordering (ascending)
    for (size_t i = 1; i < l2.asks.size(); ++i) {
        assert(l2.asks[i - 1].first < l2.asks[i].first);
    }
    
    std::cout << "  ✓ L2 market data test passed" << std::endl;
}

void testPriceLevelFIFO() {
    std::cout << "Testing price level FIFO ordering..." << std::endl;
    
    OrderBook book("BTC-USDT");
    
    // Add multiple orders at the same price
    auto order1 = std::make_shared<Order>(1, "BTC-USDT", OrderType::LIMIT, Side::BUY, 1.0, 50000.0);
    auto order2 = std::make_shared<Order>(2, "BTC-USDT", OrderType::LIMIT, Side::BUY, 1.0, 50000.0);
    auto order3 = std::make_shared<Order>(3, "BTC-USDT", OrderType::LIMIT, Side::BUY, 1.0, 50000.0);
    
    book.addOrder(order1);
    book.addOrder(order2);
    book.addOrder(order3);
    
    auto best = book.getBestOrder(Side::SELL);  // For a sell, we want best buy
    assert(best != nullptr);
    assert(best->getId() == 1);  // First order at this price level
    
    std::cout << "  ✓ FIFO ordering test passed" << std::endl;
}

int main(int argc, char* argv[]) {
    if (argc > 1 && std::string(argv[1]) != "orderbook") {
        return 0;
    }
    
    std::cout << "\n=== Running OrderBook Tests ===" << std::endl;
    
    try {
        testOrderBookCreation();
        testAddRemoveOrders();
        testBBOCalculation();
        testL2MarketData();
        testPriceLevelFIFO();
        
        std::cout << "\n✓ All OrderBook tests passed!" << std::endl;
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "\n✗ Test failed: " << e.what() << std::endl;
        return 1;
    }
}
