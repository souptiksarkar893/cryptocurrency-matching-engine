#ifndef MATCHING_ENGINE_HPP
#define MATCHING_ENGINE_HPP

#include "Order.hpp"
#include "OrderBook.hpp"
#include "TradeExecutionReporter.hpp"
#include "Logger.hpp"
#include <map>
#include <memory>
#include <mutex>
#include <atomic>
#include <functional>

namespace MatchingEngine {

struct MatchResult {
    bool success;
    std::string message;
    Order::OrderId orderId;
    double filledQuantity;
    std::vector<TradeExecution::TradeId> tradeIds;
    
    MatchResult() : success(false), orderId(0), filledQuantity(0.0) {}
};

class Engine {
public:
    using BBOCallback = std::function<void(const std::string&, const BBO&)>;
    using L2Callback = std::function<void(const L2MarketData&)>;
    
    Engine();
    ~Engine();
    
    // Order submission
    MatchResult submitOrder(const std::string& symbol,
                           OrderType orderType,
                           Side side,
                           double quantity,
                           double price = 0.0);
    
    MatchResult submitOrder(std::shared_ptr<Order> order);
    
    // Order cancellation
    bool cancelOrder(Order::OrderId orderId);
    
    // Market data
    BBO getBBO(const std::string& symbol) const;
    L2MarketData getL2Data(const std::string& symbol, size_t depth = 10) const;
    
    // Trade data
    std::vector<TradeExecution> getRecentTrades(size_t count = 100) const;
    
    // Subscriptions
    void subscribeToBBO(BBOCallback callback);
    void subscribeToL2(L2Callback callback);
    void subscribeToTrades(TradeExecutionReporter::TradeCallback callback);
    
    // Statistics
    size_t getTotalOrdersProcessed() const { return m_ordersProcessed.load(); }
    size_t getTotalTradesExecuted() const;
    
    // Configuration
    void setMakerFeeRate(double rate) { m_makerFeeRate = rate; }
    void setTakerFeeRate(double rate) { m_takerFeeRate = rate; }
    double getMakerFeeRate() const { return m_makerFeeRate; }
    double getTakerFeeRate() const { return m_takerFeeRate; }
    
private:
    // Order books per symbol
    std::map<std::string, std::shared_ptr<OrderBook>> m_orderBooks;
    
    // Trade execution reporter
    std::shared_ptr<TradeExecutionReporter> m_tradeReporter;
    
    // Logger
    std::shared_ptr<Logger> m_logger;
    
    // Order ID generation
    std::atomic<Order::OrderId> m_nextOrderId;
    
    // Statistics
    std::atomic<size_t> m_ordersProcessed;
    
    // Fee configuration
    double m_makerFeeRate;  // e.g., 0.001 for 0.1%
    double m_takerFeeRate;  // e.g., 0.002 for 0.2%
    
    // Callbacks
    std::vector<BBOCallback> m_bboCallbacks;
    std::vector<L2Callback> m_l2Callbacks;
    
    // Thread safety
    mutable std::mutex m_mutex;
    mutable std::mutex m_callbackMutex;
    
    // Core matching logic
    MatchResult processMarketOrder(std::shared_ptr<Order> order, OrderBook& book);
    MatchResult processLimitOrder(std::shared_ptr<Order> order, OrderBook& book);
    MatchResult processIOCOrder(std::shared_ptr<Order> order, OrderBook& book);
    MatchResult processFOKOrder(std::shared_ptr<Order> order, OrderBook& book);
    
    // Matching helpers
    bool matchOrder(std::shared_ptr<Order> incomingOrder,
                   OrderBook& book,
                   MatchResult& result,
                   bool cancelUnfilled = false);
    
    bool canFillCompletely(std::shared_ptr<Order> order, const OrderBook& book) const;
    
    void executeTrade(std::shared_ptr<Order> makerOrder,
                     std::shared_ptr<Order> takerOrder,
                     double quantity,
                     double price,
                     MatchResult& result);
    
    // Book management
    std::shared_ptr<OrderBook> getOrCreateOrderBook(const std::string& symbol);
    
    // Notifications
    void notifyBBOUpdate(const std::string& symbol, const BBO& bbo);
    void notifyL2Update(const L2MarketData& data);
    
    // Validation
    bool validateOrder(const Order& order, std::string& errorMsg) const;
};

} // namespace MatchingEngine

#endif // MATCHING_ENGINE_HPP
