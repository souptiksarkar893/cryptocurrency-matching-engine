# Example API Usage and Sample Code

This document provides practical examples of using the matching engine.

## Basic Usage Example

```cpp
#include "MatchingEngine.hpp"
#include <iostream>

using namespace MatchingEngine;

int main() {
    // Create the matching engine
    auto engine = std::make_shared<Engine>();
    
    // Configure fee structure (0.1% maker, 0.2% taker)
    engine->setMakerFeeRate(0.001);
    engine->setTakerFeeRate(0.002);
    
    // Subscribe to trade executions
    engine->subscribeToTrades([](const TradeExecution& trade) {
        std::cout << "Trade Executed: " << trade.toJson() << std::endl;
    });
    
    // Subscribe to BBO updates
    engine->subscribeToBBO([](const std::string& symbol, const BBO& bbo) {
        std::cout << symbol << " BBO: " << bbo.toString() << std::endl;
    });
    
    // Build the order book
    std::cout << "Building order book..." << std::endl;
    
    // Add buy orders (bids)
    engine->submitOrder("BTC-USDT", OrderType::LIMIT, Side::BUY, 1.0, 49000.0);
    engine->submitOrder("BTC-USDT", OrderType::LIMIT, Side::BUY, 2.0, 49500.0);
    engine->submitOrder("BTC-USDT", OrderType::LIMIT, Side::BUY, 1.5, 48500.0);
    
    // Add sell orders (asks)
    engine->submitOrder("BTC-USDT", OrderType::LIMIT, Side::SELL, 1.0, 51000.0);
    engine->submitOrder("BTC-USDT", OrderType::LIMIT, Side::SELL, 1.5, 50500.0);
    engine->submitOrder("BTC-USDT", OrderType::LIMIT, Side::SELL, 2.0, 51500.0);
    
    // View the order book
    L2MarketData l2 = engine->getL2Data("BTC-USDT", 5);
    std::cout << "\nOrder Book:" << std::endl;
    std::cout << l2.toJson() << std::endl;
    
    // Execute a market buy order
    std::cout << "\nExecuting market buy order for 1.5 BTC..." << std::endl;
    auto result = engine->submitOrder("BTC-USDT", OrderType::MARKET, Side::BUY, 1.5);
    
    std::cout << "Result: " << result.message << std::endl;
    std::cout << "Filled: " << result.filledQuantity << " BTC" << std::endl;
    std::cout << "Trades: " << result.tradeIds.size() << std::endl;
    
    // View trades
    auto trades = engine->getRecentTrades(10);
    std::cout << "\nRecent Trades:" << std::endl;
    for (const auto& trade : trades) {
        std::cout << "  " << trade.toString() << std::endl;
    }
    
    // View statistics
    std::cout << "\nEngine Statistics:" << std::endl;
    std::cout << "Orders Processed: " << engine->getTotalOrdersProcessed() << std::endl;
    std::cout << "Trades Executed: " << engine->getTotalTradesExecuted() << std::endl;
    
    return 0;
}
```

## Advanced Examples

### Example 1: Testing IOC Orders

```cpp
void testIOCOrder() {
    Engine engine;
    
    // Add partial liquidity
    engine.submitOrder("ETH-USDT", OrderType::LIMIT, Side::SELL, 5.0, 3100.0);
    engine.submitOrder("ETH-USDT", OrderType::LIMIT, Side::SELL, 3.0, 3150.0);
    
    // Submit IOC order for 10 ETH (only 8 available)
    auto result = engine.submitOrder("ETH-USDT", OrderType::IOC, Side::BUY, 10.0, 3200.0);
    
    std::cout << "IOC Order:" << std::endl;
    std::cout << "  Requested: 10.0 ETH" << std::endl;
    std::cout << "  Filled: " << result.filledQuantity << " ETH" << std::endl;
    std::cout << "  Trades: " << result.tradeIds.size() << std::endl;
    std::cout << "  Unfilled: " << (10.0 - result.filledQuantity) << " ETH (canceled)" << std::endl;
}
```

### Example 2: Testing FOK Orders

```cpp
void testFOKOrder() {
    Engine engine;
    
    // Add liquidity
    engine.submitOrder("BTC-USDT", OrderType::LIMIT, Side::SELL, 0.5, 50000.0);
    
    // FOK order that cannot be filled (rejected)
    auto result1 = engine.submitOrder("BTC-USDT", OrderType::FOK, Side::BUY, 1.0, 51000.0);
    std::cout << "FOK Order 1: " << result1.message << std::endl;
    std::cout << "  Filled: " << result1.filledQuantity << std::endl;
    
    // Add more liquidity
    engine.submitOrder("BTC-USDT", OrderType::LIMIT, Side::SELL, 1.0, 50000.0);
    
    // FOK order that CAN be filled (executes completely)
    auto result2 = engine.submitOrder("BTC-USDT", OrderType::FOK, Side::BUY, 1.0, 51000.0);
    std::cout << "FOK Order 2: " << result2.message << std::endl;
    std::cout << "  Filled: " << result2.filledQuantity << std::endl;
}
```

### Example 3: Multi-Symbol Trading

```cpp
void multiSymbolTrading() {
    Engine engine;
    
    // Trade BTC-USDT
    engine.submitOrder("BTC-USDT", OrderType::LIMIT, Side::BUY, 1.0, 50000.0);
    engine.submitOrder("BTC-USDT", OrderType::LIMIT, Side::SELL, 1.0, 51000.0);
    
    // Trade ETH-USDT
    engine.submitOrder("ETH-USDT", OrderType::LIMIT, Side::BUY, 10.0, 3000.0);
    engine.submitOrder("ETH-USDT", OrderType::LIMIT, Side::SELL, 10.0, 3100.0);
    
    // Trade SOL-USDT
    engine.submitOrder("SOL-USDT", OrderType::LIMIT, Side::BUY, 100.0, 100.0);
    engine.submitOrder("SOL-USDT", OrderType::LIMIT, Side::SELL, 100.0, 105.0);
    
    // Execute on each
    engine.submitOrder("BTC-USDT", OrderType::MARKET, Side::BUY, 1.0);
    engine.submitOrder("ETH-USDT", OrderType::MARKET, Side::BUY, 10.0);
    engine.submitOrder("SOL-USDT", OrderType::MARKET, Side::BUY, 100.0);
    
    // View BBO for each symbol
    std::cout << "BTC-USDT: " << engine.getBBO("BTC-USDT").toString() << std::endl;
    std::cout << "ETH-USDT: " << engine.getBBO("ETH-USDT").toString() << std::endl;
    std::cout << "SOL-USDT: " << engine.getBBO("SOL-USDT").toString() << std::endl;
}
```

### Example 4: Price-Time Priority Demonstration

```cpp
void demonstratePriceTimePriority() {
    Engine engine;
    
    // Add orders at different times and prices
    std::cout << "Adding sell orders..." << std::endl;
    auto r1 = engine.submitOrder("BTC-USDT", OrderType::LIMIT, Side::SELL, 1.0, 51000.0);
    std::cout << "  Order 1: 1.0 @ 51000 (ID: " << r1.orderId << ")" << std::endl;
    
    auto r2 = engine.submitOrder("BTC-USDT", OrderType::LIMIT, Side::SELL, 1.0, 50500.0);
    std::cout << "  Order 2: 1.0 @ 50500 (ID: " << r2.orderId << ")" << std::endl;
    
    auto r3 = engine.submitOrder("BTC-USDT", OrderType::LIMIT, Side::SELL, 1.0, 50500.0);
    std::cout << "  Order 3: 1.0 @ 50500 (ID: " << r3.orderId << ")" << std::endl;
    
    // Market buy should match in price-time order
    std::cout << "\nExecuting market buy for 2.5 BTC..." << std::endl;
    auto result = engine.submitOrder("BTC-USDT", OrderType::MARKET, Side::BUY, 2.5);
    
    auto trades = engine.getRecentTrades(3);
    std::cout << "\nTrade sequence (price-time priority):" << std::endl;
    for (size_t i = 0; i < trades.size(); ++i) {
        std::cout << "  Trade " << (i + 1) << ": "
                  << trades[i].quantity << " @ " << trades[i].price
                  << " (Maker Order: " << trades[i].makerOrderId << ")"
                  << std::endl;
    }
    
    std::cout << "\nExpected order: 50500 (Order 2), 50500 (Order 3), 51000 (Order 1)" << std::endl;
}
```

### Example 5: Callback-Driven Trading System

```cpp
class TradingBot {
public:
    TradingBot(std::shared_ptr<Engine> engine) : m_engine(engine) {
        // Subscribe to trade executions
        m_engine->subscribeToTrades([this](const TradeExecution& trade) {
            onTradeExecuted(trade);
        });
        
        // Subscribe to BBO updates
        m_engine->subscribeToBBO([this](const std::string& symbol, const BBO& bbo) {
            onBBOUpdate(symbol, bbo);
        });
    }
    
    void onTradeExecuted(const TradeExecution& trade) {
        std::cout << "[BOT] Trade executed: "
                  << trade.quantity << " " << trade.symbol
                  << " @ " << trade.price << std::endl;
        
        // React to trade (e.g., adjust positions, send alerts)
        m_totalVolume += trade.quantity;
    }
    
    void onBBOUpdate(const std::string& symbol, const BBO& bbo) {
        if (bbo.isValid()) {
            double spread = bbo.bestAsk.value() - bbo.bestBid.value();
            std::cout << "[BOT] " << symbol << " spread: " << spread << std::endl;
            
            // Example strategy: trade when spread is narrow
            if (spread < 100.0) {
                // Place an order
            }
        }
    }
    
private:
    std::shared_ptr<Engine> m_engine;
    double m_totalVolume = 0.0;
};

void runTradingBot() {
    auto engine = std::make_shared<Engine>();
    TradingBot bot(engine);
    
    // Simulate market activity
    engine->submitOrder("BTC-USDT", OrderType::LIMIT, Side::SELL, 1.0, 50500.0);
    engine->submitOrder("BTC-USDT", OrderType::MARKET, Side::BUY, 1.0);
}
```

### Example 6: Stress Testing

```cpp
void stressTest() {
    Engine engine;
    
    std::cout << "Running stress test..." << std::endl;
    
    auto start = std::chrono::high_resolution_clock::now();
    
    // Submit 100,000 orders
    for (int i = 0; i < 100000; ++i) {
        double price = 50000.0 + (i % 1000);
        engine.submitOrder("BTC-USDT", OrderType::LIMIT,
                          i % 2 == 0 ? Side::BUY : Side::SELL,
                          0.01, price);
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    
    double ordersPerSecond = 100000.0 / (duration.count() / 1000.0);
    
    std::cout << "Processed 100,000 orders in " << duration.count() << " ms" << std::endl;
    std::cout << "Throughput: " << ordersPerSecond << " orders/second" << std::endl;
    std::cout << "Orders: " << engine.getTotalOrdersProcessed() << std::endl;
    std::cout << "Trades: " << engine.getTotalTradesExecuted() << std::endl;
}
```

## API Reference Quick Guide

### Order Submission
```cpp
MatchResult submitOrder(
    const std::string& symbol,    // "BTC-USDT", "ETH-USDT", etc.
    OrderType orderType,          // MARKET, LIMIT, IOC, FOK
    Side side,                    // BUY, SELL
    double quantity,              // Amount to trade
    double price = 0.0            // Limit price (required for LIMIT)
);
```

### Market Data
```cpp
// Get best bid and offer
BBO getBBO(const std::string& symbol);

// Get L2 order book
L2MarketData getL2Data(const std::string& symbol, size_t depth = 10);

// Get recent trades
std::vector<TradeExecution> getRecentTrades(size_t count = 100);
```

### Subscriptions
```cpp
// Subscribe to trade executions
void subscribeToTrades(std::function<void(const TradeExecution&)> callback);

// Subscribe to BBO updates
void subscribeToBBO(std::function<void(const std::string&, const BBO&)> callback);

// Subscribe to L2 updates
void subscribeToL2(std::function<void(const L2MarketData&)> callback);
```

### Order Management
```cpp
// Cancel an order
bool cancelOrder(Order::OrderId orderId);
```

### Configuration
```cpp
// Set fee rates
void setMakerFeeRate(double rate);  // e.g., 0.001 for 0.1%
void setTakerFeeRate(double rate);  // e.g., 0.002 for 0.2%
```

## Expected Output Examples

### Successful Limit Order
```
Result: SUCCESS
Message: Limit order added to book
Order ID: 1
Filled Quantity: 0
Trades Executed: 0
```

### Successful Market Order
```
Result: SUCCESS
Message: Market order fully filled
Order ID: 2
Filled Quantity: 1.5
Trades Executed: 2
```

### IOC Partial Fill
```
Result: SUCCESS
Message: IOC order partially filled, remaining canceled
Order ID: 3
Filled Quantity: 0.8
Trades Executed: 2
```

### FOK Rejection
```
Result: FAILED
Message: FOK order cannot be completely filled (canceled)
Order ID: 4
Filled Quantity: 0
Trades Executed: 0
```

## Build and Run These Examples

1. Create a new file `examples.cpp` in the `src/` directory
2. Copy any example function above
3. Add to CMakeLists.txt:
   ```cmake
   add_executable(examples src/examples.cpp)
   target_link_libraries(examples matching_engine_lib)
   ```
4. Build and run:
   ```powershell
   cmake --build build --config Release
   .\build\Release\examples.exe
   ```

## Tips for Using the Engine

1. **Always check MatchResult.success** before assuming an order was filled
2. **Use callbacks** for real-time updates rather than polling
3. **Subscribe to trades** to track all executions
4. **Monitor BBO** to understand market depth
5. **Use L2 data** for detailed order book visualization
6. **Set appropriate fees** to match your exchange model
7. **Test edge cases** with IOC and FOK orders
8. **Benchmark regularly** to ensure performance requirements are met
