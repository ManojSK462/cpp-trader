"""
Benchmark runner for the Python order book implementation.
Uses the same order generation logic and seed as the C++ version.
"""

import csv
import random
import statistics
import sys
import time

from orderbook import MatchingEngine, Order, OrderType, Side


def generate_orders(n: int, seed: int = 42) -> list[Order]:
    rng = random.Random(seed)
    orders = []
    active_ids = []

    for i in range(1, n + 1):
        r = rng.random()
        if r < 0.10 and active_ids:
            # Cancel
            target_id = rng.choice(active_ids)
            orders.append(Order(
                id=target_id,
                side=Side.BUY,
                type=OrderType.CANCEL,
                price=0.0,
                quantity=0,
                timestamp=i,
            ))
        elif r < 0.40:
            # Market order
            orders.append(Order(
                id=i,
                side=Side.BUY if rng.randint(0, 1) == 0 else Side.SELL,
                type=OrderType.MARKET,
                price=0.0,
                quantity=rng.randint(1, 100),
                timestamp=i,
            ))
        else:
            # Limit order
            price = max(0.01, rng.gauss(100.0, 2.0))
            order = Order(
                id=i,
                side=Side.BUY if rng.randint(0, 1) == 0 else Side.SELL,
                type=OrderType.LIMIT,
                price=round(price, 2),
                quantity=rng.randint(1, 100),
                timestamp=i,
            )
            orders.append(order)
            active_ids.append(i)

    return orders


def run_benchmark(n: int, seed: int = 42):
    print(f"Generating {n} orders...")
    orders = generate_orders(n, seed)

    engine = MatchingEngine()
    latencies_ns = []

    print(f"Running benchmark...")
    start_total = time.perf_counter_ns()

    for order in orders:
        t0 = time.perf_counter_ns()
        engine.process(order)
        t1 = time.perf_counter_ns()
        latencies_ns.append(t1 - t0)

    end_total = time.perf_counter_ns()

    elapsed_s = (end_total - start_total) / 1e9
    throughput = n / elapsed_s

    latencies_ns.sort()
    avg = statistics.mean(latencies_ns)
    p50 = latencies_ns[len(latencies_ns) // 2]
    p95 = latencies_ns[int(len(latencies_ns) * 0.95)]
    p99 = latencies_ns[int(len(latencies_ns) * 0.99)]
    max_lat = latencies_ns[-1]

    print(f"\n=== Python Benchmark Results ===")
    print(f"Orders processed: {n}")
    print(f"Trades generated: {engine.trade_count}")
    print(f"Elapsed time:     {elapsed_s:.2f} s")
    print(f"Throughput:       {throughput / 1e3:.2f} K orders/sec")
    print(f"\nLatency (nanoseconds):")
    print(f"  avg: {avg:.0f}")
    print(f"  p50: {p50}")
    print(f"  p95: {p95}")
    print(f"  p99: {p99}")
    print(f"  max: {max_lat}")

    with open("python_benchmark_results.csv", "w", newline="") as f:
        writer = csv.writer(f)
        writer.writerow(["order_index", "latency_ns"])
        for i, lat in enumerate(latencies_ns):
            writer.writerow([i, lat])

    print(f"\nResults written to python_benchmark_results.csv")

    return {
        "throughput": throughput,
        "avg_ns": avg,
        "p50_ns": p50,
        "p95_ns": p95,
        "p99_ns": p99,
        "max_ns": max_lat,
    }


if __name__ == "__main__":
    n = 1_000_000
    if len(sys.argv) > 1:
        n = int(sys.argv[1])
    run_benchmark(n)
