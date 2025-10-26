#include "../include/Order.hpp"
#include <iostream>
#include <cassert>
#include <stdexcept>

using namespace MatchingEngine;

void testOrderCreation() {
    std::cout << "Testing order creation..." << std::endl;
    
    Order order(1, "BTC-USDT", OrderType::LIMIT, Side::BUY, 1.5, 50000.0);
    
    assert(order.getId() == 1);
    assert(order.getSymbol() == "BTC-USDT");
    assert(order.getType() == OrderType::LIMIT);
    assert(order.getSide() == Side::BUY);
    assert(order.getQuantity() == 1.5);
    assert(order.getRemainingQuantity() == 1.5);
    assert(order.getPrice() == 50000.0);
    assert(order.getStatus() == OrderStatus::NEW);
    
    std::cout << "  ✓ Order creation test passed" << std::endl;
}

void testOrderValidation() {
    std::cout << "Testing order validation..." << std::endl;
    
    // Test invalid quantity
    try {
        Order invalidOrder(1, "BTC-USDT", OrderType::LIMIT, Side::BUY, -1.0, 50000.0);
        assert(false && "Should throw for negative quantity");
    } catch (const std::invalid_argument&) {
        // Expected
    }
    
    // Test limit order without price
    try {
        Order invalidOrder(1, "BTC-USDT", OrderType::LIMIT, Side::BUY, 1.0, 0.0);
        assert(false && "Should throw for limit order without price");
    } catch (const std::invalid_argument&) {
        // Expected
    }
    
    std::cout << "  ✓ Order validation test passed" << std::endl;
}

void testOrderQuantityReduction() {
    std::cout << "Testing order quantity reduction..." << std::endl;
    
    Order order(1, "BTC-USDT", OrderType::LIMIT, Side::BUY, 2.0, 50000.0);
    
    order.reduceQuantity(0.5);
    assert(order.getRemainingQuantity() == 1.5);
    assert(order.getStatus() == OrderStatus::PARTIALLY_FILLED);
    
    order.reduceQuantity(1.5);
    assert(order.getRemainingQuantity() == 0.0);
    assert(order.isFilled());
    assert(order.getStatus() == OrderStatus::FILLED);
    
    std::cout << "  ✓ Quantity reduction test passed" << std::endl;
}

void testOrderMarketability() {
    std::cout << "Testing order marketability..." << std::endl;
    
    // Market order is always marketable
    Order marketOrder(1, "BTC-USDT", OrderType::MARKET, Side::BUY, 1.0, 0.0);
    assert(marketOrder.isMarketable(49000.0, 50000.0));
    
    // Buy limit order marketable when price >= best ask
    Order buyOrder(2, "BTC-USDT", OrderType::LIMIT, Side::BUY, 1.0, 50500.0);
    assert(buyOrder.isMarketable(49000.0, 50000.0));
    
    Order lowBuyOrder(3, "BTC-USDT", OrderType::LIMIT, Side::BUY, 1.0, 49500.0);
    assert(!lowBuyOrder.isMarketable(49000.0, 50000.0));
    
    // Sell limit order marketable when price <= best bid
    Order sellOrder(4, "BTC-USDT", OrderType::LIMIT, Side::SELL, 1.0, 48500.0);
    assert(sellOrder.isMarketable(49000.0, 50000.0));
    
    Order highSellOrder(5, "BTC-USDT", OrderType::LIMIT, Side::SELL, 1.0, 49500.0);
    assert(!highSellOrder.isMarketable(49000.0, 50000.0));
    
    std::cout << "  ✓ Order marketability test passed" << std::endl;
}

void testOrderHelperFunctions() {
    std::cout << "Testing helper functions..." << std::endl;
    
    assert(orderTypeToString(OrderType::MARKET) == "MARKET");
    assert(orderTypeToString(OrderType::LIMIT) == "LIMIT");
    assert(orderTypeToString(OrderType::IOC) == "IOC");
    assert(orderTypeToString(OrderType::FOK) == "FOK");
    
    assert(sideToString(Side::BUY) == "BUY");
    assert(sideToString(Side::SELL) == "SELL");
    
    assert(stringToOrderType("market") == OrderType::MARKET);
    assert(stringToOrderType("LIMIT") == OrderType::LIMIT);
    
    assert(stringToSide("buy") == Side::BUY);
    assert(stringToSide("SELL") == Side::SELL);
    
    std::cout << "  ✓ Helper functions test passed" << std::endl;
}

int main(int argc, char* argv[]) {
    if (argc > 1 && std::string(argv[1]) != "order") {
        return 0;
    }
    
    std::cout << "\n=== Running Order Tests ===" << std::endl;
    
    try {
        testOrderCreation();
        testOrderValidation();
        testOrderQuantityReduction();
        testOrderMarketability();
        testOrderHelperFunctions();
        
        std::cout << "\n✓ All Order tests passed!" << std::endl;
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "\n✗ Test failed: " << e.what() << std::endl;
        return 1;
    }
}
