#include "MatchingEngine.hpp"
#include "WebSocketServer.hpp"
#include "Logger.hpp"
#include <iostream>
#include <thread>
#include <chrono>

using namespace MatchingEngine;

void printBanner() {
    std::cout << "========================================" << std::endl;
    std::cout << "  Cryptocurrency Matching Engine v1.0  " << std::endl;
    std::cout << "  High-Performance Trading System      " << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << std::endl;
}

void printMenu() {
    std::cout << "\nCommands:" << std::endl;
    std::cout << "  1 - Submit Market Buy Order" << std::endl;
    std::cout << "  2 - Submit Limit Sell Order" << std::endl;
    std::cout << "  3 - View BBO" << std::endl;
    std::cout << "  4 - View Order Book (L2)" << std::endl;
    std::cout << "  5 - View Recent Trades" << std::endl;
    std::cout << "  6 - Submit Custom Order" << std::endl;
    std::cout << "  7 - Statistics" << std::endl;
    std::cout << "  0 - Exit" << std::endl;
    std::cout << "\nEnter command: ";
}

void submitCustomOrder(std::shared_ptr<Engine> engine) {
    std::string symbol, typeStr, sideStr;
    double quantity, price = 0.0;
    
    std::cout << "Symbol (e.g., BTC-USDT): ";
    std::cin >> symbol;
    
    std::cout << "Order Type (market/limit/ioc/fok): ";
    std::cin >> typeStr;
    
    std::cout << "Side (buy/sell): ";
    std::cin >> sideStr;
    
    std::cout << "Quantity: ";
    std::cin >> quantity;
    
    OrderType type = stringToOrderType(typeStr);
    
    if (type == OrderType::LIMIT) {
        std::cout << "Price: ";
        std::cin >> price;
    }
    
    Side side = stringToSide(sideStr);
    
    auto result = engine->submitOrder(symbol, type, side, quantity, price);
    
    std::cout << "\nResult: " << (result.success ? "SUCCESS" : "FAILED") << std::endl;
    std::cout << "Message: " << result.message << std::endl;
    std::cout << "Order ID: " << result.orderId << std::endl;
    std::cout << "Filled Quantity: " << result.filledQuantity << std::endl;
    std::cout << "Trades Executed: " << result.tradeIds.size() << std::endl;
}

void viewBBO(std::shared_ptr<Engine> engine) {
    std::string symbol;
    std::cout << "Symbol (e.g., BTC-USDT): ";
    std::cin >> symbol;
    
    BBO bbo = engine->getBBO(symbol);
    std::cout << "\n" << bbo.toString() << std::endl;
}

void viewOrderBook(std::shared_ptr<Engine> engine) {
    std::string symbol;
    std::cout << "Symbol (e.g., BTC-USDT): ";
    std::cin >> symbol;
    
    L2MarketData l2 = engine->getL2Data(symbol, 10);
    
    std::cout << "\n=== Order Book: " << symbol << " ===" << std::endl;
    std::cout << "\nAsks (Sell Orders):" << std::endl;
    for (auto it = l2.asks.rbegin(); it != l2.asks.rend(); ++it) {
        std::cout << "  " << it->first << " | " << it->second << std::endl;
    }
    
    std::cout << "\n--- Spread ---" << std::endl;
    
    std::cout << "\nBids (Buy Orders):" << std::endl;
    for (const auto& [price, qty] : l2.bids) {
        std::cout << "  " << price << " | " << qty << std::endl;
    }
}

void viewRecentTrades(std::shared_ptr<Engine> engine) {
    auto trades = engine->getRecentTrades(10);
    
    std::cout << "\n=== Recent Trades ===" << std::endl;
    for (const auto& trade : trades) {
        std::cout << trade.toString() << std::endl;
    }
}

void viewStatistics(std::shared_ptr<Engine> engine) {
    std::cout << "\n=== Engine Statistics ===" << std::endl;
    std::cout << "Total Orders Processed: " << engine->getTotalOrdersProcessed() << std::endl;
    std::cout << "Total Trades Executed: " << engine->getTotalTradesExecuted() << std::endl;
    std::cout << "Maker Fee Rate: " << (engine->getMakerFeeRate() * 100) << "%" << std::endl;
    std::cout << "Taker Fee Rate: " << (engine->getTakerFeeRate() * 100) << "%" << std::endl;
}

void runInteractiveDemo(std::shared_ptr<Engine> engine) {
    printBanner();
    
    // Set up logger
    auto logger = Logger::getInstance();
    logger->setLogFile("matching_engine.log");
    logger->setLogLevel(LogLevel::INFO);
    logger->enableConsoleOutput(false);  // Don't clutter interactive session
    
    // Subscribe to trades for live updates
    engine->subscribeToTrades([](const TradeExecution& trade) {
        std::cout << "\n[TRADE EXECUTED] " << trade.toString() << std::endl;
    });
    
    bool running = true;
    while (running) {
        printMenu();
        
        int choice;
        std::cin >> choice;
        
        try {
            switch (choice) {
                case 1: {
                    auto result = engine->submitOrder("BTC-USDT", OrderType::MARKET, 
                                                     Side::BUY, 1.0);
                    std::cout << "Market Buy: " << result.message << std::endl;
                    break;
                }
                case 2: {
                    auto result = engine->submitOrder("BTC-USDT", OrderType::LIMIT,
                                                     Side::SELL, 1.0, 51000.0);
                    std::cout << "Limit Sell: " << result.message << std::endl;
                    break;
                }
                case 3:
                    viewBBO(engine);
                    break;
                case 4:
                    viewOrderBook(engine);
                    break;
                case 5:
                    viewRecentTrades(engine);
                    break;
                case 6:
                    submitCustomOrder(engine);
                    break;
                case 7:
                    viewStatistics(engine);
                    break;
                case 0:
                    running = false;
                    break;
                default:
                    std::cout << "Invalid choice" << std::endl;
            }
        } catch (const std::exception& e) {
            std::cout << "Error: " << e.what() << std::endl;
        }
    }
    
    std::cout << "\nShutting down..." << std::endl;
}

void runSimpleTest(std::shared_ptr<Engine> engine) {
    std::cout << "Running simple test scenario...\n" << std::endl;
    
    // Add some limit orders to build the book
    std::cout << "Adding limit orders to book..." << std::endl;
    engine->submitOrder("BTC-USDT", OrderType::LIMIT, Side::BUY, 1.0, 49000.0);
    engine->submitOrder("BTC-USDT", OrderType::LIMIT, Side::BUY, 2.0, 49500.0);
    engine->submitOrder("BTC-USDT", OrderType::LIMIT, Side::SELL, 1.5, 50500.0);
    engine->submitOrder("BTC-USDT", OrderType::LIMIT, Side::SELL, 1.0, 51000.0);
    
    // View order book
    L2MarketData l2 = engine->getL2Data("BTC-USDT", 10);
    std::cout << "\nOrder Book JSON:\n" << l2.toJson() << std::endl;
    
    // Execute a market order
    std::cout << "\nExecuting market buy order..." << std::endl;
    auto result = engine->submitOrder("BTC-USDT", OrderType::MARKET, Side::BUY, 1.0);
    std::cout << "Result: " << result.message << std::endl;
    std::cout << "Filled: " << result.filledQuantity << std::endl;
    std::cout << "Trades: " << result.tradeIds.size() << std::endl;
    
    // View trades
    auto trades = engine->getRecentTrades(10);
    std::cout << "\nRecent trades:" << std::endl;
    for (const auto& trade : trades) {
        std::cout << trade.toJson() << std::endl;
    }
    
    // View updated BBO
    BBO bbo = engine->getBBO("BTC-USDT");
    std::cout << "\n" << bbo.toString() << std::endl;
    
    std::cout << "\nTest completed!" << std::endl;
}

int main(int argc, char* argv[]) {
    try {
        // Create matching engine
        auto engine = std::make_shared<Engine>();
        
        // Configure fees
        engine->setMakerFeeRate(0.001);  // 0.1%
        engine->setTakerFeeRate(0.002);  // 0.2%
        
        // Check if we should run in test mode
        if (argc > 1 && std::string(argv[1]) == "--test") {
            runSimpleTest(engine);
        } else {
            // Run interactive demo
            runInteractiveDemo(engine);
        }
        
    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}
