#include "OrderBook.hpp"
#include <algorithm>
#include <sstream>
#include <iomanip>

namespace MatchingEngine {

// PriceLevel implementation

void PriceLevel::addOrder(std::shared_ptr<Order> order) {
    orders.push_back(order);
    totalQuantity += order->getRemainingQuantity();
}

void PriceLevel::removeOrder(Order::OrderId orderId) {
    auto it = std::find_if(orders.begin(), orders.end(),
                          [orderId](const std::shared_ptr<Order>& order) {
                              return order->getId() == orderId;
                          });
    
    if (it != orders.end()) {
        totalQuantity -= (*it)->getRemainingQuantity();
        orders.erase(it);
    }
}

void PriceLevel::updateQuantity(Order::OrderId orderId, double newRemaining) {
    auto it = std::find_if(orders.begin(), orders.end(),
                          [orderId](const std::shared_ptr<Order>& order) {
                              return order->getId() == orderId;
                          });
    
    if (it != orders.end()) {
        double oldRemaining = (*it)->getRemainingQuantity();
        totalQuantity += (newRemaining - oldRemaining);
    }
}

// BBO implementation

std::string BBO::toString() const {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(8);
    oss << "BBO[Bid=";
    if (bestBid.has_value()) {
        oss << bestBid.value() << "(" << bidQuantity.value() << ")";
    } else {
        oss << "N/A";
    }
    oss << ", Ask=";
    if (bestAsk.has_value()) {
        oss << bestAsk.value() << "(" << askQuantity.value() << ")";
    } else {
        oss << "N/A";
    }
    oss << "]";
    return oss.str();
}

// L2MarketData implementation

std::string L2MarketData::toJson() const {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(8);
    oss << "{";
    oss << "\"timestamp\":\"" << timestamp << "\",";
    oss << "\"symbol\":\"" << symbol << "\",";
    
    oss << "\"asks\":[";
    for (size_t i = 0; i < asks.size(); ++i) {
        oss << "[\"" << asks[i].first << "\",\"" << asks[i].second << "\"]";
        if (i < asks.size() - 1) oss << ",";
    }
    oss << "],";
    
    oss << "\"bids\":[";
    for (size_t i = 0; i < bids.size(); ++i) {
        oss << "[\"" << bids[i].first << "\",\"" << bids[i].second << "\"]";
        if (i < bids.size() - 1) oss << ",";
    }
    oss << "]";
    
    oss << "}";
    return oss.str();
}

// OrderBook implementation

OrderBook::OrderBook(const std::string& symbol)
    : m_symbol(symbol) {
}

void OrderBook::addOrder(std::shared_ptr<Order> order) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    if (order->getSide() == Side::BUY) {
        auto& level = m_bids[order->getPrice()];
        if (level.orders.empty()) {
            level.price = order->getPrice();
        }
        level.addOrder(order);
    } else {
        auto& level = m_asks[order->getPrice()];
        if (level.orders.empty()) {
            level.price = order->getPrice();
        }
        level.addOrder(order);
    }
    
    m_orders[order->getId()] = order;
}

bool OrderBook::removeOrder(Order::OrderId orderId) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    auto it = m_orders.find(orderId);
    if (it == m_orders.end()) {
        return false;
    }
    
    auto order = it->second;
    double price = order->getPrice();
    Side side = order->getSide();
    
    if (side == Side::BUY) {
        auto priceIt = m_bids.find(price);
        if (priceIt != m_bids.end()) {
            priceIt->second.removeOrder(orderId);
            if (priceIt->second.orders.empty()) {
                m_bids.erase(priceIt);
            }
        }
    } else {
        auto priceIt = m_asks.find(price);
        if (priceIt != m_asks.end()) {
            priceIt->second.removeOrder(orderId);
            if (priceIt->second.orders.empty()) {
                m_asks.erase(priceIt);
            }
        }
    }
    
    m_orders.erase(it);
    return true;
}

std::shared_ptr<Order> OrderBook::getOrder(Order::OrderId orderId) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    auto it = m_orders.find(orderId);
    if (it != m_orders.end()) {
        return it->second;
    }
    return nullptr;
}

BBO OrderBook::getBBO() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    BBO bbo;
    
    if (!m_bids.empty()) {
        const auto& bestBid = m_bids.begin()->second;
        bbo.bestBid = bestBid.price;
        bbo.bidQuantity = bestBid.totalQuantity;
    }
    
    if (!m_asks.empty()) {
        const auto& bestAsk = m_asks.begin()->second;
        bbo.bestAsk = bestAsk.price;
        bbo.askQuantity = bestAsk.totalQuantity;
    }
    
    return bbo;
}

L2MarketData OrderBook::getL2Data(size_t depth) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    L2MarketData data;
    data.symbol = m_symbol;
    
    // Generate timestamp
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()) % 1000;
    
    std::ostringstream oss;
    oss << std::put_time(std::gmtime(&time_t), "%Y-%m-%dT%H:%M:%S");
    oss << "." << std::setfill('0') << std::setw(3) << ms.count() << "Z";
    data.timestamp = oss.str();
    
    // Collect bids (already sorted in descending order)
    size_t count = 0;
    for (const auto& [price, level] : m_bids) {
        if (count >= depth) break;
        data.bids.emplace_back(price, level.totalQuantity);
        ++count;
    }
    
    // Collect asks (already sorted in ascending order)
    count = 0;
    for (const auto& [price, level] : m_asks) {
        if (count >= depth) break;
        data.asks.emplace_back(price, level.totalQuantity);
        ++count;
    }
    
    return data;
}

std::vector<std::shared_ptr<Order>> OrderBook::getMatchableOrders(Side side, double price) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    std::vector<std::shared_ptr<Order>> matchable;
    
    // For a buy order, we match against asks (sells)
    // For a sell order, we match against bids (buys)
    if (side == Side::BUY) {
        for (const auto& [askPrice, level] : m_asks) {
            if (askPrice <= price) {
                for (const auto& order : level.orders) {
                    if (order->getRemainingQuantity() > 0) {
                        matchable.push_back(order);
                    }
                }
            } else {
                break;  // Prices are sorted, no need to continue
            }
        }
    } else {
        for (const auto& [bidPrice, level] : m_bids) {
            if (bidPrice >= price) {
                for (const auto& order : level.orders) {
                    if (order->getRemainingQuantity() > 0) {
                        matchable.push_back(order);
                    }
                }
            } else {
                break;  // Prices are sorted, no need to continue
            }
        }
    }
    
    return matchable;
}

std::shared_ptr<Order> OrderBook::getBestOrder(Side side) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    // For a buy order (aggressor), we want the best sell (ask)
    // For a sell order (aggressor), we want the best buy (bid)
    if (side == Side::BUY) {
        if (!m_asks.empty()) {
            const auto& bestLevel = m_asks.begin()->second;
            if (!bestLevel.orders.empty()) {
                return bestLevel.orders.front();
            }
        }
    } else {
        if (!m_bids.empty()) {
            const auto& bestLevel = m_bids.begin()->second;
            if (!bestLevel.orders.empty()) {
                return bestLevel.orders.front();
            }
        }
    }
    
    return nullptr;
}

bool OrderBook::isEmpty() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_orders.empty();
}

size_t OrderBook::getOrderCount() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_orders.size();
}

} // namespace MatchingEngine
