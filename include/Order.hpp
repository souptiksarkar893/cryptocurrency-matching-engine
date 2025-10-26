#ifndef ORDER_HPP
#define ORDER_HPP

#include <string>
#include <chrono>
#include <cstdint>

namespace MatchingEngine {

enum class OrderType {
    MARKET,
    LIMIT,
    IOC,    // Immediate-Or-Cancel
    FOK     // Fill-Or-Kill
};

enum class Side {
    BUY,
    SELL
};

enum class OrderStatus {
    NEW,
    PARTIALLY_FILLED,
    FILLED,
    CANCELED,
    REJECTED
};

class Order {
public:
    using OrderId = uint64_t;
    using Timestamp = std::chrono::time_point<std::chrono::system_clock, std::chrono::microseconds>;
    
    Order(OrderId id,
          const std::string& symbol,
          OrderType orderType,
          Side side,
          double quantity,
          double price = 0.0);
    
    // Getters
    OrderId getId() const { return m_id; }
    const std::string& getSymbol() const { return m_symbol; }
    OrderType getType() const { return m_orderType; }
    Side getSide() const { return m_side; }
    double getQuantity() const { return m_quantity; }
    double getRemainingQuantity() const { return m_remainingQuantity; }
    double getPrice() const { return m_price; }
    Timestamp getTimestamp() const { return m_timestamp; }
    OrderStatus getStatus() const { return m_status; }
    
    // Setters
    void setStatus(OrderStatus status) { m_status = status; }
    void reduceQuantity(double amount);
    
    // Utility
    bool isFilled() const { return m_remainingQuantity == 0.0; }
    bool isMarketable(double bestBid, double bestAsk) const;
    std::string toString() const;
    
private:
    OrderId m_id;
    std::string m_symbol;
    OrderType m_orderType;
    Side m_side;
    double m_quantity;
    double m_remainingQuantity;
    double m_price;
    Timestamp m_timestamp;
    OrderStatus m_status;
};

// Helper functions
std::string orderTypeToString(OrderType type);
std::string sideToString(Side side);
std::string orderStatusToString(OrderStatus status);
OrderType stringToOrderType(const std::string& str);
Side stringToSide(const std::string& str);

} // namespace MatchingEngine

#endif // ORDER_HPP
