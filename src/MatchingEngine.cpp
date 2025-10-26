#include "MatchingEngine.hpp"
#include <sstream>
#include <algorithm>

namespace MatchingEngine {

Engine::Engine()
    : m_tradeReporter(std::make_shared<TradeExecutionReporter>()),
      m_logger(Logger::getInstance()),
      m_nextOrderId(1),
      m_ordersProcessed(0),
      m_makerFeeRate(0.001),  // 0.1% default
      m_takerFeeRate(0.002) { // 0.2% default
    
    m_logger->info("Matching Engine initialized");
}

Engine::~Engine() {
    m_logger->info("Matching Engine shutting down");
}

MatchResult Engine::submitOrder(const std::string& symbol,
                                OrderType orderType,
                                Side side,
                                double quantity,
                                double price) {
    auto order = std::make_shared<Order>(
        m_nextOrderId++, symbol, orderType, side, quantity, price);
    
    return submitOrder(order);
}

MatchResult Engine::submitOrder(std::shared_ptr<Order> order) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    m_ordersProcessed++;
    
    MatchResult result;
    result.orderId = order->getId();
    
    // Validate order
    std::string errorMsg;
    if (!validateOrder(*order, errorMsg)) {
        result.success = false;
        result.message = errorMsg;
        order->setStatus(OrderStatus::REJECTED);
        m_logger->error("Order rejected: " + errorMsg + " - " + order->toString());
        return result;
    }
    
    m_logger->info("Processing order: " + order->toString());
    
    // Get or create order book
    auto book = getOrCreateOrderBook(order->getSymbol());
    
    // Process based on order type
    switch (order->getType()) {
        case OrderType::MARKET:
            result = processMarketOrder(order, *book);
            break;
        case OrderType::LIMIT:
            result = processLimitOrder(order, *book);
            break;
        case OrderType::IOC:
            result = processIOCOrder(order, *book);
            break;
        case OrderType::FOK:
            result = processFOKOrder(order, *book);
            break;
    }
    
    // Notify BBO and L2 updates
    BBO bbo = book->getBBO();
    notifyBBOUpdate(order->getSymbol(), bbo);
    
    L2MarketData l2 = book->getL2Data();
    notifyL2Update(l2);
    
    m_logger->info("Order processing complete: " + result.message);
    
    return result;
}

bool Engine::cancelOrder(Order::OrderId orderId) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    // Find the order across all order books
    for (auto& [symbol, book] : m_orderBooks) {
        auto order = book->getOrder(orderId);
        if (order) {
            if (book->removeOrder(orderId)) {
                order->setStatus(OrderStatus::CANCELED);
                m_logger->info("Order canceled: " + std::to_string(orderId));
                
                // Notify updates
                BBO bbo = book->getBBO();
                notifyBBOUpdate(symbol, bbo);
                notifyL2Update(book->getL2Data());
                
                return true;
            }
        }
    }
    
    m_logger->warning("Cancel failed: Order not found: " + std::to_string(orderId));
    return false;
}

BBO Engine::getBBO(const std::string& symbol) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    auto it = m_orderBooks.find(symbol);
    if (it != m_orderBooks.end()) {
        return it->second->getBBO();
    }
    return BBO();
}

L2MarketData Engine::getL2Data(const std::string& symbol, size_t depth) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    auto it = m_orderBooks.find(symbol);
    if (it != m_orderBooks.end()) {
        return it->second->getL2Data(depth);
    }
    
    L2MarketData empty;
    empty.symbol = symbol;
    return empty;
}

std::vector<TradeExecution> Engine::getRecentTrades(size_t count) const {
    return m_tradeReporter->getRecentTrades(count);
}

void Engine::subscribeToBBO(BBOCallback callback) {
    std::lock_guard<std::mutex> lock(m_callbackMutex);
    m_bboCallbacks.push_back(callback);
}

void Engine::subscribeToL2(L2Callback callback) {
    std::lock_guard<std::mutex> lock(m_callbackMutex);
    m_l2Callbacks.push_back(callback);
}

void Engine::subscribeToTrades(TradeExecutionReporter::TradeCallback callback) {
    m_tradeReporter->subscribe(callback);
}

size_t Engine::getTotalTradesExecuted() const {
    return m_tradeReporter->getTotalTradeCount();
}

// Private methods

MatchResult Engine::processMarketOrder(std::shared_ptr<Order> order, OrderBook& book) {
    MatchResult result;
    result.orderId = order->getId();
    
    // Market orders execute immediately at best available price(s)
    bool matched = matchOrder(order, book, result, true);
    
    if (order->isFilled()) {
        result.success = true;
        result.message = "Market order fully filled";
    } else if (result.filledQuantity > 0) {
        result.success = true;
        result.message = "Market order partially filled, remaining canceled";
        order->setStatus(OrderStatus::CANCELED);
    } else {
        result.success = false;
        result.message = "Market order could not be filled (no liquidity)";
        order->setStatus(OrderStatus::REJECTED);
    }
    
    return result;
}

MatchResult Engine::processLimitOrder(std::shared_ptr<Order> order, OrderBook& book) {
    MatchResult result;
    result.orderId = order->getId();
    
    // Try to match immediately
    bool matched = matchOrder(order, book, result, false);
    
    if (order->isFilled()) {
        result.success = true;
        result.message = "Limit order fully filled";
    } else {
        // Add remaining quantity to book
        book.addOrder(order);
        result.success = true;
        
        if (result.filledQuantity > 0) {
            result.message = "Limit order partially filled, remaining on book";
        } else {
            result.message = "Limit order added to book";
        }
    }
    
    return result;
}

MatchResult Engine::processIOCOrder(std::shared_ptr<Order> order, OrderBook& book) {
    MatchResult result;
    result.orderId = order->getId();
    
    // IOC: fill what you can immediately, cancel the rest
    bool matched = matchOrder(order, book, result, true);
    
    if (order->isFilled()) {
        result.success = true;
        result.message = "IOC order fully filled";
    } else if (result.filledQuantity > 0) {
        result.success = true;
        result.message = "IOC order partially filled, remaining canceled";
        order->setStatus(OrderStatus::CANCELED);
    } else {
        result.success = false;
        result.message = "IOC order not filled (canceled)";
        order->setStatus(OrderStatus::CANCELED);
    }
    
    return result;
}

MatchResult Engine::processFOKOrder(std::shared_ptr<Order> order, OrderBook& book) {
    MatchResult result;
    result.orderId = order->getId();
    
    // FOK: check if entire order can be filled
    if (!canFillCompletely(order, book)) {
        result.success = false;
        result.message = "FOK order cannot be completely filled (canceled)";
        order->setStatus(OrderStatus::CANCELED);
        return result;
    }
    
    // Execute the full order
    bool matched = matchOrder(order, book, result, false);
    
    if (order->isFilled()) {
        result.success = true;
        result.message = "FOK order fully filled";
    } else {
        // This shouldn't happen if canFillCompletely was correct
        result.success = false;
        result.message = "FOK order execution failed (internal error)";
        order->setStatus(OrderStatus::REJECTED);
    }
    
    return result;
}

bool Engine::matchOrder(std::shared_ptr<Order> incomingOrder,
                       OrderBook& book,
                       MatchResult& result,
                       bool cancelUnfilled) {
    
    bool hasMatched = false;
    
    while (incomingOrder->getRemainingQuantity() > 0) {
        // Get best counter order
        auto bestOrder = book.getBestOrder(incomingOrder->getSide());
        
        if (!bestOrder) {
            break;  // No more orders to match
        }
        
        // Check price compatibility
        bool canMatch = false;
        double matchPrice = bestOrder->getPrice();
        
        if (incomingOrder->getType() == OrderType::MARKET) {
            canMatch = true;
        } else {
            // For limit orders, check price-time priority
            if (incomingOrder->getSide() == Side::BUY) {
                // Buy order can match if our price >= ask price
                canMatch = incomingOrder->getPrice() >= bestOrder->getPrice();
            } else {
                // Sell order can match if our price <= bid price
                canMatch = incomingOrder->getPrice() <= bestOrder->getPrice();
            }
        }
        
        if (!canMatch) {
            break;  // No price match
        }
        
        // Calculate fill quantity
        double fillQty = std::min(
            incomingOrder->getRemainingQuantity(),
            bestOrder->getRemainingQuantity()
        );
        
        // Execute trade
        executeTrade(bestOrder, incomingOrder, fillQty, matchPrice, result);
        hasMatched = true;
        
        // Update order quantities
        incomingOrder->reduceQuantity(fillQty);
        bestOrder->reduceQuantity(fillQty);
        
        // Remove filled order from book
        if (bestOrder->isFilled()) {
            book.removeOrder(bestOrder->getId());
        }
    }
    
    return hasMatched;
}

bool Engine::canFillCompletely(std::shared_ptr<Order> order, const OrderBook& book) const {
    double remainingQty = order->getRemainingQuantity();
    
    // Simulate matching to see if we have enough liquidity
    auto bestOrder = book.getBestOrder(order->getSide());
    
    while (bestOrder && remainingQty > 0) {
        // Check price compatibility
        bool canMatch = false;
        
        if (order->getType() == OrderType::MARKET) {
            canMatch = true;
        } else {
            if (order->getSide() == Side::BUY) {
                canMatch = order->getPrice() >= bestOrder->getPrice();
            } else {
                canMatch = order->getPrice() <= bestOrder->getPrice();
            }
        }
        
        if (!canMatch) {
            break;
        }
        
        // Reduce remaining by available quantity
        remainingQty -= bestOrder->getRemainingQuantity();
        
        // This is a simplified check - in reality we'd need to traverse the book
        // For now, we check only the best order
        break;
    }
    
    return remainingQty <= 0;
}

void Engine::executeTrade(std::shared_ptr<Order> makerOrder,
                         std::shared_ptr<Order> takerOrder,
                         double quantity,
                         double price,
                         MatchResult& result) {
    
    // Report trade
    TradeExecution::TradeId tradeId = m_tradeReporter->reportTrade(
        takerOrder->getSymbol(),
        price,
        quantity,
        takerOrder->getSide(),
        makerOrder->getId(),
        takerOrder->getId(),
        m_makerFeeRate,
        m_takerFeeRate
    );
    
    result.tradeIds.push_back(tradeId);
    result.filledQuantity += quantity;
    
    std::ostringstream oss;
    oss << "Trade executed: ID=" << tradeId
        << ", Price=" << price
        << ", Qty=" << quantity
        << ", Maker=" << makerOrder->getId()
        << ", Taker=" << takerOrder->getId();
    
    m_logger->logTrade(tradeId, oss.str());
}

std::shared_ptr<OrderBook> Engine::getOrCreateOrderBook(const std::string& symbol) {
    auto it = m_orderBooks.find(symbol);
    if (it == m_orderBooks.end()) {
        auto book = std::make_shared<OrderBook>(symbol);
        m_orderBooks[symbol] = book;
        m_logger->info("Created order book for symbol: " + symbol);
        return book;
    }
    return it->second;
}

void Engine::notifyBBOUpdate(const std::string& symbol, const BBO& bbo) {
    std::lock_guard<std::mutex> lock(m_callbackMutex);
    for (const auto& callback : m_bboCallbacks) {
        callback(symbol, bbo);
    }
}

void Engine::notifyL2Update(const L2MarketData& data) {
    std::lock_guard<std::mutex> lock(m_callbackMutex);
    for (const auto& callback : m_l2Callbacks) {
        callback(data);
    }
}

bool Engine::validateOrder(const Order& order, std::string& errorMsg) const {
    if (order.getSymbol().empty()) {
        errorMsg = "Invalid symbol";
        return false;
    }
    
    if (order.getQuantity() <= 0) {
        errorMsg = "Invalid quantity";
        return false;
    }
    
    if (order.getType() == OrderType::LIMIT && order.getPrice() <= 0) {
        errorMsg = "Limit order requires valid price";
        return false;
    }
    
    return true;
}

} // namespace MatchingEngine
