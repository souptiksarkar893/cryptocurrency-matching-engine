#ifndef ORDERBOOK_HPP
#define ORDERBOOK_HPP

#include "Order.hpp"
#include <map>
#include <deque>
#include <memory>
#include <mutex>
#include <vector>
#include <optional>

namespace MatchingEngine {

// Price level containing orders at the same price with FIFO ordering
struct PriceLevel {
    double price;
    double totalQuantity;
    std::deque<std::shared_ptr<Order>> orders;
    
    PriceLevel() : price(0.0), totalQuantity(0.0) {}
    PriceLevel(double p) : price(p), totalQuantity(0.0) {}
    
    void addOrder(std::shared_ptr<Order> order);
    void removeOrder(Order::OrderId orderId);
    void updateQuantity(Order::OrderId orderId, double newRemaining);
};

// BBO (Best Bid and Offer) structure
struct BBO {
    std::optional<double> bestBid;
    std::optional<double> bestAsk;
    std::optional<double> bidQuantity;
    std::optional<double> askQuantity;
    
    bool isValid() const {
        return bestBid.has_value() && bestAsk.has_value();
    }
    
    std::string toString() const;
};

// L2 Market Data structure
struct L2MarketData {
    std::string timestamp;
    std::string symbol;
    std::vector<std::pair<double, double>> bids;  // [price, quantity]
    std::vector<std::pair<double, double>> asks;  // [price, quantity]
    
    std::string toJson() const;
};

class OrderBook {
public:
    explicit OrderBook(const std::string& symbol);
    
    // Order management
    void addOrder(std::shared_ptr<Order> order);
    bool removeOrder(Order::OrderId orderId);
    std::shared_ptr<Order> getOrder(Order::OrderId orderId) const;
    
    // BBO and market data
    BBO getBBO() const;
    L2MarketData getL2Data(size_t depth = 10) const;
    
    // Matching
    std::vector<std::shared_ptr<Order>> getMatchableOrders(Side side, double price) const;
    std::shared_ptr<Order> getBestOrder(Side side) const;
    
    // Book state
    bool isEmpty() const;
    size_t getOrderCount() const;
    
    const std::string& getSymbol() const { return m_symbol; }
    
private:
    std::string m_symbol;
    
    // Price levels: std::map ensures sorted order
    // For bids: std::greater for descending order (highest first)
    // For asks: std::less for ascending order (lowest first)
    std::map<double, PriceLevel, std::greater<double>> m_bids;
    std::map<double, PriceLevel, std::less<double>> m_asks;
    
    // Order lookup
    std::map<Order::OrderId, std::shared_ptr<Order>> m_orders;
    
    // Thread safety
    mutable std::mutex m_mutex;
    
    // Helper methods
    void removePriceLevelIfEmpty(Side side, double price);
    std::map<double, PriceLevel, std::greater<double>>& getBidMap() { return m_bids; }
    std::map<double, PriceLevel, std::less<double>>& getAskMap() { return m_asks; }
    const std::map<double, PriceLevel, std::greater<double>>& getBidMap() const { return m_bids; }
    const std::map<double, PriceLevel, std::less<double>>& getAskMap() const { return m_asks; }
};

} // namespace MatchingEngine

#endif // ORDERBOOK_HPP
