# Matching Engine Configuration Guide

This document describes how to configure the matching engine for different use cases.

## Configuration Options

### 1. Fee Configuration

The engine supports a maker-taker fee model:

```cpp
Engine engine;

// Set maker fee (liquidity providers)
engine.setMakerFeeRate(0.001);  // 0.1% = 10 basis points

// Set taker fee (liquidity takers)
engine.setTakerFeeRate(0.002);  // 0.2% = 20 basis points
```

**Common Fee Structures:**

| Exchange Type | Maker Fee | Taker Fee |
|---------------|-----------|-----------|
| Retail Crypto | 0.1% - 0.2% | 0.2% - 0.4% |
| Professional | 0.02% - 0.05% | 0.05% - 0.1% |
| High-Volume | 0% - 0.01% | 0.01% - 0.05% |
| Maker Rebate | -0.02% | 0.05% |

**Example Configurations:**

```cpp
// Binance-style fees
engine.setMakerFeeRate(0.001);   // 0.1%
engine.setTakerFeeRate(0.001);   // 0.1%

// Coinbase Pro style
engine.setMakerFeeRate(0.005);   // 0.5%
engine.setTakerFeeRate(0.005);   // 0.5%

// Kraken style (volume-based, this is tier 1)
engine.setMakerFeeRate(0.0016);  // 0.16%
engine.setTakerFeeRate(0.0026);  // 0.26%

// Market maker incentive (negative maker fee = rebate)
engine.setMakerFeeRate(-0.0002); // -0.02% (rebate)
engine.setTakerFeeRate(0.0005);  // 0.05%
```

### 2. Logging Configuration

```cpp
auto logger = Logger::getInstance();

// Set log level
logger->setLogLevel(LogLevel::INFO);  // DEBUG, INFO, WARNING, ERROR, CRITICAL

// Set log file
logger->setLogFile("matching_engine.log");

// Enable/disable console output
logger->enableConsoleOutput(true);

// Example configurations:
// Development: DEBUG level, console enabled
logger->setLogLevel(LogLevel::DEBUG);
logger->enableConsoleOutput(true);

// Production: INFO level, file only
logger->setLogLevel(LogLevel::INFO);
logger->enableConsoleOutput(false);

// Trading (minimal logging): WARNING level, file only
logger->setLogLevel(LogLevel::WARNING);
logger->enableConsoleOutput(false);
```

### 3. Market Data Configuration

```cpp
// Configure L2 depth (number of price levels)
size_t depth = 10;  // Top 10 bids and asks
L2MarketData l2 = engine.getL2Data("BTC-USDT", depth);

// Common depth configurations:
// Retail display: 5-10 levels
// Professional traders: 20-50 levels
// Market makers: 100+ levels
// Full book: all levels (no limit)
```

### 4. Performance Tuning

#### Compiler Optimization Flags

**CMakeLists.txt:**
```cmake
# For maximum performance
if(MSVC)
    add_compile_options(/O2 /GL /arch:AVX2)
    add_link_options(/LTCG)
else()
    add_compile_options(-O3 -march=native -flto)
endif()

# For debugging
if(MSVC)
    add_compile_options(/Od /Zi)
else()
    add_compile_options(-O0 -g)
endif()
```

#### Thread Configuration

```cpp
// The engine uses per-order-book mutexes
// For multi-symbol parallelism, process different symbols in different threads

std::vector<std::thread> workers;

for (const auto& symbol : {"BTC-USDT", "ETH-USDT", "SOL-USDT"}) {
    workers.emplace_back([&engine, symbol]() {
        // Process orders for this symbol
        engine.submitOrder(symbol, ...);
    });
}

for (auto& worker : workers) {
    worker.join();
}
```

### 5. Memory Configuration

The engine uses dynamic memory allocation. For high-frequency scenarios:

```cpp
// Preallocate order IDs by reserving a range
// Current implementation uses atomic increment
// For ultra-low latency, consider:
// - Object pools for orders
// - Custom allocators
// - Memory-mapped order storage
```

## Use Case Configurations

### Configuration 1: Retail Exchange

**Goal**: User-friendly, moderate fees, comprehensive logging

```cpp
void configureRetailExchange(Engine& engine) {
    // Moderate fees
    engine.setMakerFeeRate(0.001);  // 0.1%
    engine.setTakerFeeRate(0.002);  // 0.2%
    
    // Detailed logging
    auto logger = Logger::getInstance();
    logger->setLogLevel(LogLevel::INFO);
    logger->setLogFile("retail_exchange.log");
    logger->enableConsoleOutput(true);
    
    // Subscribe to all trades for display
    engine.subscribeToTrades([](const TradeExecution& trade) {
        std::cout << "Trade: " << trade.toJson() << std::endl;
    });
    
    // Subscribe to BBO for price display
    engine.subscribeToBBO([](const std::string& symbol, const BBO& bbo) {
        std::cout << symbol << ": " << bbo.toString() << std::endl;
    });
}
```

### Configuration 2: Professional Trading Platform

**Goal**: Low fees, high performance, minimal logging

```cpp
void configureProfessionalPlatform(Engine& engine) {
    // Low fees
    engine.setMakerFeeRate(0.0002);  // 0.02%
    engine.setTakerFeeRate(0.0005);  // 0.05%
    
    // Minimal logging (performance critical)
    auto logger = Logger::getInstance();
    logger->setLogLevel(LogLevel::WARNING);
    logger->setLogFile("pro_platform.log");
    logger->enableConsoleOutput(false);
    
    // Selective subscriptions (only critical events)
    engine.subscribeToTrades([](const TradeExecution& trade) {
        // Store trade in database asynchronously
    });
}
```

### Configuration 3: Market Maker Incentive Program

**Goal**: Attract liquidity providers with rebates

```cpp
void configureMarketMakerProgram(Engine& engine) {
    // Maker rebate, taker fee
    engine.setMakerFeeRate(-0.0001);  // -0.01% (rebate)
    engine.setTakerFeeRate(0.0003);   // 0.03%
    
    // Track maker/taker volumes
    std::map<std::string, double> makerVolume;
    std::map<std::string, double> takerVolume;
    
    engine.subscribeToTrades([&](const TradeExecution& trade) {
        // Track volumes for rebate calculation
        makerVolume[std::to_string(trade.makerOrderId)] += trade.quantity;
        takerVolume[std::to_string(trade.takerOrderId)] += trade.quantity;
    });
}
```

### Configuration 4: High-Frequency Trading Environment

**Goal**: Ultra-low latency, minimal overhead

```cpp
void configureHFTEnvironment(Engine& engine) {
    // Competitive fees
    engine.setMakerFeeRate(0.0);      // 0%
    engine.setTakerFeeRate(0.0001);   // 0.01%
    
    // Critical errors only
    auto logger = Logger::getInstance();
    logger->setLogLevel(LogLevel::CRITICAL);
    logger->setLogFile("hft.log");
    logger->enableConsoleOutput(false);
    
    // No callbacks (polling for latency consistency)
    // Access data via direct API calls when needed
}
```

### Configuration 5: Simulation/Backtesting

**Goal**: Detailed logging, no fees, comprehensive data

```cpp
void configureBacktesting(Engine& engine) {
    // No fees for simulation
    engine.setMakerFeeRate(0.0);
    engine.setTakerFeeRate(0.0);
    
    // Comprehensive logging
    auto logger = Logger::getInstance();
    logger->setLogLevel(LogLevel::DEBUG);
    logger->setLogFile("backtest_" + getCurrentTimestamp() + ".log");
    logger->enableConsoleOutput(true);
    
    // Store all trades for analysis
    std::vector<TradeExecution> allTrades;
    engine.subscribeToTrades([&allTrades](const TradeExecution& trade) {
        allTrades.push_back(trade);
    });
    
    // Store all BBO updates for replay
    std::vector<std::pair<std::string, BBO>> bboHistory;
    engine.subscribeToBBO([&bboHistory](const std::string& symbol, const BBO& bbo) {
        bboHistory.emplace_back(symbol, bbo);
    });
}
```

## Environment-Specific Settings

### Development Environment

```cmake
# CMakeLists.txt
set(CMAKE_BUILD_TYPE Debug)
add_compile_definitions(DEBUG_MODE)
```

```cpp
#ifdef DEBUG_MODE
    logger->setLogLevel(LogLevel::DEBUG);
    logger->enableConsoleOutput(true);
#else
    logger->setLogLevel(LogLevel::INFO);
    logger->enableConsoleOutput(false);
#endif
```

### Production Environment

```cmake
# CMakeLists.txt
set(CMAKE_BUILD_TYPE Release)
add_compile_definitions(PRODUCTION_MODE)
```

```cpp
#ifdef PRODUCTION_MODE
    logger->setLogLevel(LogLevel::WARNING);
    logger->setLogFile("/var/log/matching_engine/production.log");
    logger->enableConsoleOutput(false);
    
    // Enable production monitoring
    // Connect to metrics system (Prometheus, etc.)
#endif
```

## Symbol Configuration

```cpp
// Define trading symbols with metadata
struct SymbolConfig {
    std::string symbol;
    double minQuantity;
    double maxQuantity;
    double tickSize;
    double lotSize;
};

std::vector<SymbolConfig> symbols = {
    {"BTC-USDT", 0.001, 1000.0, 0.01, 0.001},
    {"ETH-USDT", 0.01, 10000.0, 0.01, 0.01},
    {"SOL-USDT", 0.1, 100000.0, 0.001, 0.1},
};

// Validate orders against symbol config
bool validateOrder(const Order& order, const SymbolConfig& config) {
    if (order.getQuantity() < config.minQuantity) return false;
    if (order.getQuantity() > config.maxQuantity) return false;
    // Validate tick size, lot size, etc.
    return true;
}
```

## Performance Configuration Matrix

| Scenario | Log Level | Console | Callbacks | Fees | Priority |
|----------|-----------|---------|-----------|------|----------|
| Development | DEBUG | Yes | All | 0% | Debugging |
| Testing | INFO | Yes | All | 0.1% | Functionality |
| Staging | INFO | No | Critical | Real | Validation |
| Production | WARNING | No | Critical | Real | Performance |
| HFT | CRITICAL | No | None | Low | Latency |
| Simulation | DEBUG | Yes | All | 0% | Accuracy |

## Monitoring Configuration

```cpp
// Example: Integrate with monitoring system
class MetricsCollector {
public:
    void recordOrderSubmission(uint64_t orderId, double latencyUs) {
        // Send to Prometheus, StatsD, etc.
    }
    
    void recordTrade(const TradeExecution& trade) {
        // Update trade volume metrics
    }
    
    void recordBBOUpdate(const std::string& symbol, double spreadBps) {
        // Track spread metrics
    }
};

// Integrate with engine
engine.subscribeToTrades([&metrics](const TradeExecution& trade) {
    metrics.recordTrade(trade);
});
```

## Best Practices

1. **Development**: Use DEBUG logging and console output
2. **Testing**: Use INFO logging with all callbacks enabled
3. **Production**: Use WARNING/ERROR logging, file-only output
4. **HFT**: Minimize logging and callbacks, poll when needed
5. **Monitoring**: Always track key metrics regardless of environment
6. **Fees**: Test with production fee structure in staging
7. **Symbols**: Validate all order parameters against symbol configuration
8. **Backups**: Always log to files for audit trails

## Configuration File Format (Proposal)

For future enhancement, consider a configuration file:

```json
{
  "engine": {
    "name": "CryptoMatchingEngine",
    "version": "1.0.0"
  },
  "fees": {
    "makerRate": 0.001,
    "takerRate": 0.002
  },
  "logging": {
    "level": "INFO",
    "file": "matching_engine.log",
    "console": true,
    "rotation": {
      "maxSize": "100MB",
      "maxFiles": 10
    }
  },
  "performance": {
    "threadPoolSize": 4,
    "maxOrdersPerSecond": 100000
  },
  "symbols": [
    {
      "symbol": "BTC-USDT",
      "minQuantity": 0.001,
      "maxQuantity": 1000.0,
      "tickSize": 0.01
    }
  ]
}
```

This configuration guide provides flexible options for different deployment scenarios while maintaining the engine's high-performance characteristics.
