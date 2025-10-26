#include "Order.hpp"
#include <sstream>
#include <iomanip>
#include <stdexcept>

namespace MatchingEngine {

Order::Order(OrderId id,
             const std::string& symbol,
             OrderType orderType,
             Side side,
             double quantity,
             double price)
    : m_id(id),
      m_symbol(symbol),
      m_orderType(orderType),
      m_side(side),
      m_quantity(quantity),
      m_remainingQuantity(quantity),
      m_price(price),
      m_timestamp(std::chrono::time_point_cast<std::chrono::microseconds>(
          std::chrono::system_clock::now())),
      m_status(OrderStatus::NEW) {
    
    if (quantity <= 0.0) {
        throw std::invalid_argument("Order quantity must be positive");
    }
    
    if (orderType == OrderType::LIMIT && price <= 0.0) {
        throw std::invalid_argument("Limit order must have positive price");
    }
}

void Order::reduceQuantity(double amount) {
    if (amount < 0.0 || amount > m_remainingQuantity) {
        throw std::invalid_argument("Invalid quantity reduction");
    }
    
    m_remainingQuantity -= amount;
    
    if (m_remainingQuantity < 1e-8) {  // Account for floating point precision
        m_remainingQuantity = 0.0;
        m_status = OrderStatus::FILLED;
    } else if (m_remainingQuantity < m_quantity) {
        m_status = OrderStatus::PARTIALLY_FILLED;
    }
}

bool Order::isMarketable(double bestBid, double bestAsk) const {
    if (m_orderType == OrderType::MARKET) {
        return true;
    }
    
    if (m_side == Side::BUY) {
        // Buy order is marketable if price >= best ask
        return bestAsk > 0.0 && m_price >= bestAsk;
    } else {
        // Sell order is marketable if price <= best bid
        return bestBid > 0.0 && m_price <= bestBid;
    }
}

std::string Order::toString() const {
    std::ostringstream oss;
    oss << "Order[ID=" << m_id
        << ", Symbol=" << m_symbol
        << ", Type=" << orderTypeToString(m_orderType)
        << ", Side=" << sideToString(m_side)
        << ", Qty=" << std::fixed << std::setprecision(8) << m_quantity
        << ", Remaining=" << m_remainingQuantity
        << ", Price=" << m_price
        << ", Status=" << orderStatusToString(m_status)
        << "]";
    return oss.str();
}

// Helper functions implementation

std::string orderTypeToString(OrderType type) {
    switch (type) {
        case OrderType::MARKET: return "MARKET";
        case OrderType::LIMIT: return "LIMIT";
        case OrderType::IOC: return "IOC";
        case OrderType::FOK: return "FOK";
        default: return "UNKNOWN";
    }
}

std::string sideToString(Side side) {
    switch (side) {
        case Side::BUY: return "BUY";
        case Side::SELL: return "SELL";
        default: return "UNKNOWN";
    }
}

std::string orderStatusToString(OrderStatus status) {
    switch (status) {
        case OrderStatus::NEW: return "NEW";
        case OrderStatus::PARTIALLY_FILLED: return "PARTIALLY_FILLED";
        case OrderStatus::FILLED: return "FILLED";
        case OrderStatus::CANCELED: return "CANCELED";
        case OrderStatus::REJECTED: return "REJECTED";
        default: return "UNKNOWN";
    }
}

OrderType stringToOrderType(const std::string& str) {
    if (str == "market" || str == "MARKET") return OrderType::MARKET;
    if (str == "limit" || str == "LIMIT") return OrderType::LIMIT;
    if (str == "ioc" || str == "IOC") return OrderType::IOC;
    if (str == "fok" || str == "FOK") return OrderType::FOK;
    throw std::invalid_argument("Invalid order type: " + str);
}

Side stringToSide(const std::string& str) {
    if (str == "buy" || str == "BUY") return Side::BUY;
    if (str == "sell" || str == "SELL") return Side::SELL;
    throw std::invalid_argument("Invalid side: " + str);
}

} // namespace MatchingEngine
