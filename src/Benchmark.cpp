#include "Benchmark.h"
#include "MatchingEngine.h"

#include <algorithm>
#include <chrono>
#include <fstream>
#include <random>

namespace engine {

Benchmark::Benchmark(uint64_t num_orders, uint64_t seed)
    : num_orders_(num_orders), seed_(seed) {}

std::vector<Order> Benchmark::generate_orders() const {
    std::mt19937_64 rng(seed_);
    std::normal_distribution<double> price_dist(100.0, 2.0);
    std::uniform_int_distribution<uint64_t> qty_dist(1, 100);
    std::uniform_real_distribution<double> type_dist(0.0, 1.0);
    std::uniform_int_distribution<int> side_dist(0, 1);

    std::vector<Order> orders;
    orders.reserve(num_orders_);

    std::vector<uint64_t> active_ids;
    active_ids.reserve(num_orders_ / 10);

    for (uint64_t i = 1; i <= num_orders_; ++i) {
        double r = type_dist(rng);
        Order o{};
        o.id = i;
        o.timestamp = i;

        if (r < 0.10 && !active_ids.empty()) {
            // Cancel order
            std::uniform_int_distribution<std::size_t> idx_dist(0, active_ids.size() - 1);
            o.type = OrderType::CANCEL;
            o.id = active_ids[idx_dist(rng)];
            o.side = Side::BUY;
            o.price = 0.0;
            o.quantity = 0;
        } else if (r < 0.40) {
            // Market order
            o.type = OrderType::MARKET;
            o.side = side_dist(rng) == 0 ? Side::BUY : Side::SELL;
            o.price = 0.0;
            o.quantity = qty_dist(rng);
        } else {
            // Limit order
            o.type = OrderType::LIMIT;
            o.side = side_dist(rng) == 0 ? Side::BUY : Side::SELL;
            o.price = std::max(0.01, price_dist(rng));
            o.quantity = qty_dist(rng);
            active_ids.push_back(o.id);
        }

        orders.push_back(o);
    }

    return orders;
}

BenchmarkResult Benchmark::run() {
    auto orders = generate_orders();
    std::vector<uint64_t> latencies;
    latencies.reserve(num_orders_);

    MatchingEngine engine;

    // Warmup: first 10,000 orders
    uint64_t warmup_count = std::min(num_orders_, static_cast<uint64_t>(10000));
    for (uint64_t i = 0; i < warmup_count; ++i) {
        engine.process(orders[i]);
    }

    // Reset engine for timed run
    engine = MatchingEngine{};

    using clock = std::chrono::high_resolution_clock;
    auto run_start = clock::now();

    for (auto& order : orders) {
        auto t0 = clock::now();
        engine.process(order);
        auto t1 = clock::now();

        uint64_t ns = static_cast<uint64_t>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count()
        );
        latencies.push_back(ns);
    }

    auto run_end = clock::now();
    double elapsed = std::chrono::duration<double>(run_end - run_start).count();

    std::sort(latencies.begin(), latencies.end());

    BenchmarkResult result{};
    result.total_orders = num_orders_;
    result.total_trades = engine.total_trades();
    result.elapsed_seconds = elapsed;
    result.throughput = static_cast<double>(num_orders_) / elapsed;

    uint64_t sum = 0;
    for (auto l : latencies) sum += l;
    result.avg_latency_ns = static_cast<double>(sum) / static_cast<double>(latencies.size());

    auto percentile = [&](double p) -> double {
        std::size_t idx = static_cast<std::size_t>(p * static_cast<double>(latencies.size()));
        if (idx >= latencies.size()) idx = latencies.size() - 1;
        return static_cast<double>(latencies[idx]);
    };

    result.p50_latency_ns = percentile(0.50);
    result.p95_latency_ns = percentile(0.95);
    result.p99_latency_ns = percentile(0.99);
    result.max_latency_ns = static_cast<double>(latencies.back());

    write_csv("benchmark_results.csv", latencies);

    return result;
}

void Benchmark::write_csv(const std::string& filepath, const std::vector<uint64_t>& latencies) const {
    std::ofstream out(filepath);
    if (!out.is_open()) return;

    out << "order_index,latency_ns\n";
    for (std::size_t i = 0; i < latencies.size(); ++i) {
        out << i << "," << latencies[i] << "\n";
    }
}

}  // namespace engine
