#pragma once

#include "Order.h"

#include <cstdint>
#include <string>
#include <vector>

namespace engine {

struct BenchmarkResult {
    uint64_t total_orders;
    uint64_t total_trades;
    double elapsed_seconds;
    double throughput;          // orders per second
    double avg_latency_ns;
    double p50_latency_ns;
    double p95_latency_ns;
    double p99_latency_ns;
    double max_latency_ns;
};

class Benchmark {
public:
    explicit Benchmark(uint64_t num_orders, uint64_t seed = 42);

    BenchmarkResult run();
    void write_csv(const std::string& filepath, const std::vector<uint64_t>& latencies) const;

private:
    std::vector<Order> generate_orders() const;

    uint64_t num_orders_;
    uint64_t seed_;
};

}  // namespace engine
