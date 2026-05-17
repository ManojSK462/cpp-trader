# Order Matching Engine (For Purely Academic purpose)

A limit order book and matching engine written in C++17. Processes large number of orders per second with sub-microsecond latency. Includes a Python equivalent for direct performance comparison.

Financial exchanges match buyers and sellers. When someone wants to buy a stock at $100 and someone else wants to sell at $100, the matching engine pairs them and executes the trade — in nanoseconds.

This project implements the core algorithm behind that process: a price-time priority order book that accepts limit orders, market orders, and cancellations, then matches them as efficiently as possible.

## Performance

Benchmarked on a single thread processing 1,000,000 synthetic orders:

| Metric | C++ | Python | Speedup |
|--------|-----|--------|---------|
| Throughput | 2.19M orders/sec | 242K orders/sec | 9x |
| Median latency | 300 ns | 2,700 ns | 9x |
| p95 latency | 900 ns | 10,000 ns | 11x |
| p99 latency | 1,300 ns | 15,400 ns | 12x |

## Architecture

```
┌─────────────────────────────────────────────┐
│              Matching Engine                 │
│                                             │
│  ┌─────────────────────────────────────┐    │
│  │            Order Book               │    │
│  │                                     │    │
│  │  Bids (sorted desc)    Asks (sorted)│    │
│  │  ┌──────────────┐  ┌──────────────┐│    │
│  │  │ 101.50: [...] │  │  99.80: [...]││    │
│  │  │ 101.00: [...] │  │ 100.00: [...]││    │
│  │  │ 100.50: [...] │  │ 100.20: [...]││    │
│  │  └──────────────┘  └──────────────┘│    │
│  │                                     │    │
│  │  Order Index (ID → location)        │    │
│  └─────────────────────────────────────┘    │
│                                             │
│  Input: Order ──→ Match ──→ Output: Trades  │
└─────────────────────────────────────────────┘
```

## Usage

### Benchmark Mode

Run with synthetic orders and measure throughput/latency:

```bash
./build/Release/orderbook --benchmark          # default 1M orders
./build/Release/orderbook --benchmark 5000000  # custom count
```
