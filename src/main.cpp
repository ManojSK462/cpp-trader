#include "Benchmark.h"
#include "MatchingEngine.h"
#include "Order.h"

#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

using namespace engine;

static void print_result(const BenchmarkResult& r) {
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "\n=== Benchmark Results ===\n";
    std::cout << "Orders processed: " << r.total_orders << "\n";
    std::cout << "Trades generated: " << r.total_trades << "\n";
    std::cout << "Elapsed time:     " << r.elapsed_seconds << " s\n";
    std::cout << "Throughput:       " << r.throughput / 1e6 << " M orders/sec\n";
    std::cout << "\nLatency (nanoseconds):\n";
    std::cout << "  avg: " << r.avg_latency_ns << "\n";
    std::cout << "  p50: " << r.p50_latency_ns << "\n";
    std::cout << "  p95: " << r.p95_latency_ns << "\n";
    std::cout << "  p99: " << r.p99_latency_ns << "\n";
    std::cout << "  max: " << r.max_latency_ns << "\n";
    std::cout << "\nResults written to benchmark_results.csv\n";
}

static void run_interactive() {
    MatchingEngine engine;
    uint64_t next_id = 1;

    std::cout << "Order Matching Engine - Interactive Mode\n";
    std::cout << "Commands:\n";
    std::cout << "  buy  <price> <qty>   place limit buy\n";
    std::cout << "  sell <price> <qty>   place limit sell\n";
    std::cout << "  mbuy <qty>           market buy\n";
    std::cout << "  msell <qty>          market sell\n";
    std::cout << "  cancel <id>          cancel order\n";
    std::cout << "  book                 show top of book\n";
    std::cout << "  quit                 exit\n\n";

    std::string line;
    while (std::getline(std::cin, line)) {
        if (line.empty()) continue;

        std::istringstream iss(line);
        std::string cmd;
        iss >> cmd;

        if (cmd == "quit" || cmd == "exit") break;

        if (cmd == "book") {
            auto bid = engine.book().best_bid();
            auto ask = engine.book().best_ask();
            std::cout << "  Best bid: ";
            if (bid) std::cout << bid->price << " x " << bid->quantity;
            else std::cout << "---";
            std::cout << "\n  Best ask: ";
            if (ask) std::cout << ask->price << " x " << ask->quantity;
            else std::cout << "---";
            std::cout << "\n  Orders in book: " << engine.book().order_count() << "\n";
            continue;
        }

        Order order{};
        order.id = next_id++;
        order.timestamp = static_cast<uint64_t>(
            std::chrono::high_resolution_clock::now().time_since_epoch().count()
        );

        if (cmd == "buy") {
            double price; uint64_t qty;
            if (!(iss >> price >> qty)) { std::cout << "Usage: buy <price> <qty>\n"; continue; }
            order.side = Side::BUY;
            order.type = OrderType::LIMIT;
            order.price = price;
            order.quantity = qty;
        } else if (cmd == "sell") {
            double price; uint64_t qty;
            if (!(iss >> price >> qty)) { std::cout << "Usage: sell <price> <qty>\n"; continue; }
            order.side = Side::SELL;
            order.type = OrderType::LIMIT;
            order.price = price;
            order.quantity = qty;
        } else if (cmd == "mbuy") {
            uint64_t qty;
            if (!(iss >> qty)) { std::cout << "Usage: mbuy <qty>\n"; continue; }
            order.side = Side::BUY;
            order.type = OrderType::MARKET;
            order.quantity = qty;
        } else if (cmd == "msell") {
            uint64_t qty;
            if (!(iss >> qty)) { std::cout << "Usage: msell <qty>\n"; continue; }
            order.side = Side::SELL;
            order.type = OrderType::MARKET;
            order.quantity = qty;
        } else if (cmd == "cancel") {
            uint64_t id;
            if (!(iss >> id)) { std::cout << "Usage: cancel <id>\n"; continue; }
            order.id = id;
            order.type = OrderType::CANCEL;
            --next_id;
        } else {
            std::cout << "Unknown command: " << cmd << "\n";
            continue;
        }

        auto trades = engine.process(order);
        if (order.type != OrderType::CANCEL) {
            std::cout << "  Order " << order.id << " accepted\n";
        }
        for (const auto& t : trades) {
            std::cout << "  TRADE: " << t.quantity << " @ " << t.price
                      << " (buy=" << t.buy_order_id << " sell=" << t.sell_order_id << ")\n";
        }
    }
}

int main(int argc, char* argv[]) {
    if (argc > 1 && std::string(argv[1]) == "--benchmark") {
        uint64_t n = 1000000;
        if (argc > 2) {
            n = static_cast<uint64_t>(std::atoll(argv[2]));
            if (n == 0) n = 1000000;
        }

        std::cout << "Running benchmark with " << n << " orders...\n";
        Benchmark bench(n);
        auto result = bench.run();
        print_result(result);
    } else {
        run_interactive();
    }

    return 0;
}
