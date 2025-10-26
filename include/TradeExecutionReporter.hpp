#ifndef TRADE_EXECUTION_REPORTER_HPP
#define TRADE_EXECUTION_REPORTER_HPP

#include "Order.hpp"
#include <string>
#include <chrono>
#include <vector>
#include <mutex>
#include <functional>

namespace MatchingEngine {

struct TradeExecution {
    using TradeId = uint64_t;
    using Timestamp = std::chrono::time_point<std::chrono::system_clock, std::chrono::microseconds>;
    
    TradeId tradeId;
    Timestamp timestamp;
    std::string symbol;
    double price;
    double quantity;
    Side aggressorSide;
    Order::OrderId makerOrderId;
    Order::OrderId takerOrderId;
    
    // Optional fee information (for bonus feature)
    double makerFee;
    double takerFee;
    
    TradeExecution(TradeId id,
                   const std::string& sym,
                   double p,
                   double q,
                   Side aggSide,
                   Order::OrderId makerId,
                   Order::OrderId takerId);
    
    std::string toJson() const;
    std::string toString() const;
};

class TradeExecutionReporter {
public:
    using TradeCallback = std::function<void(const TradeExecution&)>;
    
    TradeExecutionReporter();
    
    // Generate and report trade
    TradeExecution::TradeId reportTrade(
        const std::string& symbol,
        double price,
        double quantity,
        Side aggressorSide,
        Order::OrderId makerOrderId,
        Order::OrderId takerOrderId,
        double makerFeeRate = 0.0,
        double takerFeeRate = 0.0);
    
    // Subscribe to trade executions
    void subscribe(TradeCallback callback);
    
    // Get trade history
    std::vector<TradeExecution> getRecentTrades(size_t count = 100) const;
    TradeExecution::TradeId getLastTradeId() const;
    
    // Statistics
    size_t getTotalTradeCount() const;
    double getTotalVolume(const std::string& symbol) const;
    
private:
    TradeExecution::TradeId m_nextTradeId;
    std::vector<TradeExecution> m_tradeHistory;
    std::vector<TradeCallback> m_subscribers;
    mutable std::mutex m_mutex;
    
    static constexpr size_t MAX_HISTORY_SIZE = 10000;
    
    void notifySubscribers(const TradeExecution& trade);
};

} // namespace MatchingEngine

#endif // TRADE_EXECUTION_REPORTER_HPP
