#include "MatchingEngine.hpp"
#include "Logger.hpp"
#include <iostream>
#include <chrono>
#include <vector>
#include <random>
#include <iomanip>

using namespace MatchingEngine;

class PerformanceBenchmark {
public:
    PerformanceBenchmark(std::shared_ptr<Engine> engine)
        : m_engine(engine), m_rng(std::random_device{}()) {}
    
    void runAllBenchmarks() {
        std::cout << "========================================" << std::endl;
        std::cout << "  Matching Engine Performance Benchmark" << std::endl;
        std::cout << "========================================\n" << std::endl;
        
        benchmarkOrderSubmission();
        benchmarkMatching();
        benchmarkBBOCalculation();
        benchmarkThroughput();
        
        std::cout << "\n========================================" << std::endl;
        std::cout << "  Benchmark Complete" << std::endl;
        std::cout << "========================================" << std::endl;
    }
    
private:
    std::shared_ptr<Engine> m_engine;
    std::mt19937 m_rng;
    
    void benchmarkOrderSubmission() {
        std::cout << "=== Benchmark: Order Submission ===" << std::endl;
        
        const int numOrders = 10000;
        std::vector<double> latencies;
        latencies.reserve(numOrders);
        
        for (int i = 0; i < numOrders; ++i) {
            auto start = std::chrono::high_resolution_clock::now();
            
            double price = 50000.0 + (std::uniform_real_distribution<>(-1000, 1000)(m_rng));
            m_engine->submitOrder("BTC-USDT", OrderType::LIMIT, 
                                 i % 2 == 0 ? Side::BUY : Side::SELL,
                                 0.1, price);
            
            auto end = std::chrono::high_resolution_clock::now();
            auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
            latencies.push_back(duration.count());
        }
        
        printStatistics("Order Submission", latencies);
    }
    
    void benchmarkMatching() {
        std::cout << "\n=== Benchmark: Order Matching ===" << std::endl;
        
        // First, add some limit orders
        for (int i = 0; i < 1000; ++i) {
            m_engine->submitOrder("ETH-USDT", OrderType::LIMIT, Side::BUY, 0.1, 3000.0);
            m_engine->submitOrder("ETH-USDT", OrderType::LIMIT, Side::SELL, 0.1, 3100.0);
        }
        
        const int numOrders = 5000;
        std::vector<double> latencies;
        latencies.reserve(numOrders);
        
        for (int i = 0; i < numOrders; ++i) {
            auto start = std::chrono::high_resolution_clock::now();
            
            // Submit marketable orders
            m_engine->submitOrder("ETH-USDT", OrderType::MARKET,
                                 i % 2 == 0 ? Side::BUY : Side::SELL, 0.05);
            
            auto end = std::chrono::high_resolution_clock::now();
            auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start);
            latencies.push_back(duration.count());
        }
        
        printStatistics("Order Matching", latencies);
    }
    
    void benchmarkBBOCalculation() {
        std::cout << "\n=== Benchmark: BBO Calculation ===" << std::endl;
        
        const int numCalls = 100000;
        std::vector<double> latencies;
        latencies.reserve(numCalls);
        
        for (int i = 0; i < numCalls; ++i) {
            auto start = std::chrono::high_resolution_clock::now();
            
            m_engine->getBBO("BTC-USDT");
            
            auto end = std::chrono::high_resolution_clock::now();
            auto duration = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start);
            latencies.push_back(duration.count() / 1000.0);  // Convert to microseconds
        }
        
        printStatistics("BBO Calculation", latencies);
    }
    
    void benchmarkThroughput() {
        std::cout << "\n=== Benchmark: System Throughput ===" << std::endl;
        
        const int duration_seconds = 5;
        const int target_ops = 100000;
        
        auto start = std::chrono::high_resolution_clock::now();
        int opsCompleted = 0;
        
        while (opsCompleted < target_ops) {
            double price = 50000.0 + (std::uniform_real_distribution<>(-100, 100)(m_rng));
            m_engine->submitOrder("BTC-USDT", OrderType::LIMIT,
                                 opsCompleted % 2 == 0 ? Side::BUY : Side::SELL,
                                 0.01, price);
            opsCompleted++;
        }
        
        auto end = std::chrono::high_resolution_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
        
        double seconds = duration.count() / 1000.0;
        double throughput = opsCompleted / seconds;
        
        std::cout << "Operations: " << opsCompleted << std::endl;
        std::cout << "Duration: " << std::fixed << std::setprecision(2) 
                  << seconds << " seconds" << std::endl;
        std::cout << "Throughput: " << std::fixed << std::setprecision(0)
                  << throughput << " orders/sec" << std::endl;
        
        std::cout << "\nTotal Orders Processed: " << m_engine->getTotalOrdersProcessed() << std::endl;
        std::cout << "Total Trades Executed: " << m_engine->getTotalTradesExecuted() << std::endl;
    }
    
    void printStatistics(const std::string& name, const std::vector<double>& latencies) {
        if (latencies.empty()) return;
        
        std::vector<double> sorted = latencies;
        std::sort(sorted.begin(), sorted.end());
        
        double sum = 0;
        for (double val : sorted) {
            sum += val;
        }
        double mean = sum / sorted.size();
        
        double p50 = sorted[sorted.size() * 50 / 100];
        double p95 = sorted[sorted.size() * 95 / 100];
        double p99 = sorted[sorted.size() * 99 / 100];
        double min = sorted.front();
        double max = sorted.back();
        
        std::cout << std::fixed << std::setprecision(2);
        std::cout << "Operations: " << latencies.size() << std::endl;
        std::cout << "Mean: " << mean << " μs" << std::endl;
        std::cout << "Min: " << min << " μs" << std::endl;
        std::cout << "P50: " << p50 << " μs" << std::endl;
        std::cout << "P95: " << p95 << " μs" << std::endl;
        std::cout << "P99: " << p99 << " μs" << std::endl;
        std::cout << "Max: " << max << " μs" << std::endl;
    }
};

int main() {
    try {
        // Create matching engine
        auto engine = std::make_shared<Engine>();
        
        // Disable console logging for benchmarks
        auto logger = Logger::getInstance();
        logger->enableConsoleOutput(false);
        logger->setLogLevel(LogLevel::WARNING);
        
        // Run benchmarks
        PerformanceBenchmark benchmark(engine);
        benchmark.runAllBenchmarks();
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}
