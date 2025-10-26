#ifndef WEBSOCKET_SERVER_HPP
#define WEBSOCKET_SERVER_HPP

#include "MatchingEngine.hpp"
#include <string>
#include <thread>
#include <atomic>
#include <set>
#include <memory>

namespace MatchingEngine {

// Simple WebSocket/HTTP server for order submission and market data streaming
// Note: For production, consider using libraries like Boost.Beast or uWebSockets
class WebSocketServer {
public:
    explicit WebSocketServer(std::shared_ptr<Engine> engine, int port = 8080);
    ~WebSocketServer();
    
    // Server control
    void start();
    void stop();
    bool isRunning() const { return m_running.load(); }
    
    // Configuration
    void setPort(int port) { m_port = port; }
    int getPort() const { return m_port; }
    
private:
    std::shared_ptr<Engine> m_engine;
    int m_port;
    std::atomic<bool> m_running;
    std::thread m_serverThread;
    
    // Server loop (simplified implementation)
    void serverLoop();
    
    // Request handlers
    std::string handleOrderSubmission(const std::string& request);
    std::string handleMarketDataRequest(const std::string& request);
    std::string handleTradeDataRequest(const std::string& request);
    
    // JSON parsing and generation helpers
    std::string createJsonResponse(bool success, const std::string& message, 
                                   const std::string& data = "");
    std::string createErrorResponse(const std::string& error);
};

} // namespace MatchingEngine

#endif // WEBSOCKET_SERVER_HPP
