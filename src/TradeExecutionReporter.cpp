#include "TradeExecutionReporter.hpp"
#include <sstream>
#include <iomanip>
#include <algorithm>

namespace MatchingEngine {

TradeExecution::TradeExecution(TradeId id,
                               const std::string& sym,
                               double p,
                               double q,
                               Side aggSide,
                               Order::OrderId makerId,
                               Order::OrderId takerId)
    : tradeId(id),
      timestamp(std::chrono::time_point_cast<std::chrono::microseconds>(
          std::chrono::system_clock::now())),
      symbol(sym),
      price(p),
      quantity(q),
      aggressorSide(aggSide),
      makerOrderId(makerId),
      takerOrderId(takerId),
      makerFee(0.0),
      takerFee(0.0) {
}

std::string TradeExecution::toJson() const {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(8);
    
    // Format timestamp
    auto time_t = std::chrono::system_clock::to_time_t(
        std::chrono::time_point_cast<std::chrono::system_clock::duration>(timestamp));
    auto us = std::chrono::duration_cast<std::chrono::microseconds>(
        timestamp.time_since_epoch()) % 1000000;
    
    std::ostringstream tsOss;
    tsOss << std::put_time(std::gmtime(&time_t), "%Y-%m-%dT%H:%M:%S");
    tsOss << "." << std::setfill('0') << std::setw(6) << us.count() << "Z";
    
    oss << "{";
    oss << "\"timestamp\":\"" << tsOss.str() << "\",";
    oss << "\"symbol\":\"" << symbol << "\",";
    oss << "\"trade_id\":\"" << tradeId << "\",";
    oss << "\"price\":\"" << price << "\",";
    oss << "\"quantity\":\"" << quantity << "\",";
    oss << "\"aggressor_side\":\"" << sideToString(aggressorSide) << "\",";
    oss << "\"maker_order_id\":\"" << makerOrderId << "\",";
    oss << "\"taker_order_id\":\"" << takerOrderId << "\"";
    
    if (makerFee > 0.0 || takerFee > 0.0) {
        oss << ",\"maker_fee\":\"" << makerFee << "\"";
        oss << ",\"taker_fee\":\"" << takerFee << "\"";
    }
    
    oss << "}";
    return oss.str();
}

std::string TradeExecution::toString() const {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(8);
    oss << "Trade[ID=" << tradeId
        << ", Symbol=" << symbol
        << ", Price=" << price
        << ", Qty=" << quantity
        << ", Aggressor=" << sideToString(aggressorSide)
        << ", Maker=" << makerOrderId
        << ", Taker=" << takerOrderId
        << "]";
    return oss.str();
}

// TradeExecutionReporter implementation

TradeExecutionReporter::TradeExecutionReporter()
    : m_nextTradeId(1) {
}

TradeExecution::TradeId TradeExecutionReporter::reportTrade(
    const std::string& symbol,
    double price,
    double quantity,
    Side aggressorSide,
    Order::OrderId makerOrderId,
    Order::OrderId takerOrderId,
    double makerFeeRate,
    double takerFeeRate) {
    
    std::lock_guard<std::mutex> lock(m_mutex);
    
    TradeExecution trade(m_nextTradeId++, symbol, price, quantity,
                        aggressorSide, makerOrderId, takerOrderId);
    
    // Calculate fees
    double tradeValue = price * quantity;
    trade.makerFee = tradeValue * makerFeeRate;
    trade.takerFee = tradeValue * takerFeeRate;
    
    // Store in history
    m_tradeHistory.push_back(trade);
    
    // Limit history size
    if (m_tradeHistory.size() > MAX_HISTORY_SIZE) {
        m_tradeHistory.erase(m_tradeHistory.begin());
    }
    
    // Notify subscribers (without holding the lock for too long)
    auto tradeCopy = trade;
    auto subscribersCopy = m_subscribers;
    
    // Release lock before notifying
    m_mutex.unlock();
    for (const auto& callback : subscribersCopy) {
        callback(tradeCopy);
    }
    m_mutex.lock();
    
    return trade.tradeId;
}

void TradeExecutionReporter::subscribe(TradeCallback callback) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_subscribers.push_back(callback);
}

std::vector<TradeExecution> TradeExecutionReporter::getRecentTrades(size_t count) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    if (count >= m_tradeHistory.size()) {
        return m_tradeHistory;
    }
    
    return std::vector<TradeExecution>(
        m_tradeHistory.end() - count,
        m_tradeHistory.end()
    );
}

TradeExecution::TradeId TradeExecutionReporter::getLastTradeId() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_nextTradeId - 1;
}

size_t TradeExecutionReporter::getTotalTradeCount() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_nextTradeId - 1;
}

double TradeExecutionReporter::getTotalVolume(const std::string& symbol) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    double volume = 0.0;
    for (const auto& trade : m_tradeHistory) {
        if (trade.symbol == symbol) {
            volume += trade.quantity;
        }
    }
    return volume;
}

} // namespace MatchingEngine
