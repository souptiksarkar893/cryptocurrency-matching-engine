#ifndef LOGGER_HPP
#define LOGGER_HPP

#include <string>
#include <fstream>
#include <mutex>
#include <memory>
#include <sstream>

namespace MatchingEngine {

enum class LogLevel {
    DEBUG,
    INFO,
    WARNING,
    ERROR,
    CRITICAL
};

class Logger {
public:
    static std::shared_ptr<Logger> getInstance();
    
    void setLogLevel(LogLevel level) { m_logLevel = level; }
    void setLogFile(const std::string& filename);
    void enableConsoleOutput(bool enable) { m_consoleOutput = enable; }
    
    void log(LogLevel level, const std::string& message);
    void debug(const std::string& message);
    void info(const std::string& message);
    void warning(const std::string& message);
    void error(const std::string& message);
    void critical(const std::string& message);
    
    // Structured logging for trades and orders
    void logOrder(const std::string& action, uint64_t orderId, const std::string& details);
    void logTrade(uint64_t tradeId, const std::string& details);
    
    ~Logger();
    
private:
    Logger();
    
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;
    
    LogLevel m_logLevel;
    bool m_consoleOutput;
    std::ofstream m_logFile;
    std::mutex m_mutex;
    
    std::string getCurrentTimestamp() const;
    std::string logLevelToString(LogLevel level) const;
    void writeLog(LogLevel level, const std::string& message);
};

// Convenience macros
#define LOG_DEBUG(msg) Logger::getInstance()->debug(msg)
#define LOG_INFO(msg) Logger::getInstance()->info(msg)
#define LOG_WARNING(msg) Logger::getInstance()->warning(msg)
#define LOG_ERROR(msg) Logger::getInstance()->error(msg)
#define LOG_CRITICAL(msg) Logger::getInstance()->critical(msg)

} // namespace MatchingEngine

#endif // LOGGER_HPP
