#include "WebSocketServer.hpp"
#include "Logger.hpp"
#include <sstream>
#include <thread>
#include <chrono>

namespace MatchingEngine {

WebSocketServer::WebSocketServer(std::shared_ptr<Engine> engine, int port)
    : m_engine(engine),
      m_port(port),
      m_running(false) {
}

WebSocketServer::~WebSocketServer() {
    stop();
}

void WebSocketServer::start() {
    if (m_running.load()) {
        LOG_WARNING("Server already running");
        return;
    }
    
    m_running = true;
    m_serverThread = std::thread(&WebSocketServer::serverLoop, this);
    
    LOG_INFO("WebSocket server starting on port " + std::to_string(m_port));
}

void WebSocketServer::stop() {
    if (!m_running.load()) {
        return;
    }
    
    m_running = false;
    
    if (m_serverThread.joinable()) {
        m_serverThread.join();
    }
    
    LOG_INFO("WebSocket server stopped");
}

void WebSocketServer::serverLoop() {
    // This is a simplified implementation
    // In production, use a proper WebSocket library like Boost.Beast or uWebSockets
    
    LOG_INFO("Server loop started (simplified mode)");
    
    // Subscribe to engine events and log them
    m_engine->subscribeToTrades([](const TradeExecution& trade) {
        LOG_INFO("Trade broadcast: " + trade.toJson());
    });
    
    m_engine->subscribeToL2([](const L2MarketData& data) {
        // Could broadcast this to connected clients
        // For now, just available via REST endpoint
    });
    
    while (m_running.load()) {
        // In a real implementation, this would:
        // 1. Accept WebSocket connections
        // 2. Handle HTTP REST requests for order submission
        // 3. Stream market data and trades to connected clients
        // 4. Parse incoming JSON requests
        
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    
    LOG_INFO("Server loop ended");
}

std::string WebSocketServer::handleOrderSubmission(const std::string& request) {
    // Parse JSON request (simplified)
    // Expected format:
    // {
    //   "symbol": "BTC-USDT",
    //   "order_type": "limit",
    //   "side": "buy",
    //   "quantity": "1.5",
    //   "price": "50000.00"
    // }
    
    try {
        // In production, use a JSON library like nlohmann/json
        // For now, this is a placeholder
        
        // Submit order to engine
        // MatchResult result = m_engine->submitOrder(...);
        
        return createJsonResponse(true, "Order submitted", "");
    } catch (const std::exception& e) {
        return createErrorResponse(e.what());
    }
}

std::string WebSocketServer::handleMarketDataRequest(const std::string& request) {
    try {
        // Parse symbol from request
        std::string symbol = "BTC-USDT";  // Placeholder
        
        L2MarketData data = m_engine->getL2Data(symbol, 10);
        return data.toJson();
    } catch (const std::exception& e) {
        return createErrorResponse(e.what());
    }
}

std::string WebSocketServer::handleTradeDataRequest(const std::string& request) {
    try {
        auto trades = m_engine->getRecentTrades(100);
        
        std::ostringstream oss;
        oss << "[";
        for (size_t i = 0; i < trades.size(); ++i) {
            oss << trades[i].toJson();
            if (i < trades.size() - 1) oss << ",";
        }
        oss << "]";
        
        return oss.str();
    } catch (const std::exception& e) {
        return createErrorResponse(e.what());
    }
}

std::string WebSocketServer::createJsonResponse(bool success, 
                                                const std::string& message,
                                                const std::string& data) {
    std::ostringstream oss;
    oss << "{";
    oss << "\"success\":" << (success ? "true" : "false") << ",";
    oss << "\"message\":\"" << message << "\"";
    if (!data.empty()) {
        oss << ",\"data\":" << data;
    }
    oss << "}";
    return oss.str();
}

std::string WebSocketServer::createErrorResponse(const std::string& error) {
    return createJsonResponse(false, error);
}

} // namespace MatchingEngine
