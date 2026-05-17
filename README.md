# Order Matching Engine

A high-performance limit order book and matching engine written in C++17. Processes over 2 million orders per second with sub-microsecond latency. Includes a Python equivalent for direct performance comparison.

## What This Does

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

**Key data structures:**

- `std::map` with price as key — keeps price levels sorted, O(log n) insert/lookup
- `std::deque` at each price level — maintains FIFO time priority within a price
- `std::unordered_map` for order index — O(1) cancel by order ID

**Matching rules (price-time priority):**

1. Incoming buy matches against the lowest available sell price
2. Incoming sell matches against the highest available buy price
3. At the same price level, earlier orders fill first
4. Partial fills are supported — an order can match across multiple price levels

## Building

Requirements: CMake 3.16+, C++17 compiler (MSVC, GCC, or Clang).

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

On Windows with Visual Studio:

```bash
cmake -B build -G "Visual Studio 16 2019" -A x64
cmake --build build --config Release
```

The binary is produced at `build/Release/orderbook` (or `orderbook.exe` on Windows).

## Usage

### Benchmark Mode

Run with synthetic orders and measure throughput/latency:

```bash
./build/Release/orderbook --benchmark          # default 1M orders
./build/Release/orderbook --benchmark 5000000  # custom count
```

Output includes throughput, average/p50/p95/p99/max latency, and writes per-order latencies to `benchmark_results.csv`.

### Interactive Mode

Run without arguments for a command-line trading interface:

```bash
./build/Release/orderbook
```

Commands:

| Command | Description |
|---------|-------------|
| `buy <price> <qty>` | Place a limit buy order |
| `sell <price> <qty>` | Place a limit sell order |
| `mbuy <qty>` | Place a market buy order |
| `msell <qty>` | Place a market sell order |
| `cancel <id>` | Cancel an order by ID |
| `book` | Display current best bid/ask and order count |
| `quit` | Exit |

Example session:

```
> sell 100.00 50
  Order 1 accepted
> sell 99.50 30
  Order 2 accepted
> buy 100.00 20
  Order 3 accepted
  TRADE: 20 @ 99.5 (buy=3 sell=2)
> book
  Best bid: ---
  Best ask: 99.5 x 10
  Orders in book: 2
```

### Python Comparison

```bash
python python/benchmark.py            # default 1M orders
python python/benchmark.py 5000000    # custom count
```

### Latency Visualization

After running both benchmarks:

```bash
pip install matplotlib numpy
python scripts/compare.py
```

Produces `latency_comparison.png` with side-by-side latency distribution histograms.

## Project Structure

```
├── include/
│   ├── Order.h              # Order and enum definitions
│   ├── Trade.h              # Trade output struct
│   ├── OrderBook.h          # Order book interface
│   ├── MatchingEngine.h     # Engine interface
│   └── Benchmark.h          # Benchmark harness interface
├── src/
│   ├── main.cpp             # Entry point (CLI + benchmark mode)
│   ├── OrderBook.cpp        # Order book implementation
│   ├── MatchingEngine.cpp   # Matching logic
│   └── Benchmark.cpp        # Benchmark runner and order generation
├── python/
│   ├── orderbook.py         # Python equivalent implementation
│   └── benchmark.py         # Python benchmark runner
├── scripts/
│   └── compare.py           # Comparison chart generator
└── CMakeLists.txt
```

## Design Decisions

**Why `std::map` over a flat array or skip list?**
At this scale (thousands of active price levels), the O(log n) sorted map is fast enough and keeps the implementation clear. Production systems at exchanges like NASDAQ use custom array-backed structures for O(1) access to top-of-book, but the added complexity is not justified here.

**Why measure per-order latency instead of just throughput?**
Throughput hides tail latency. A system doing 5M orders/sec on average can still have 100μs spikes that matter in real trading. The p99 number tells the real story.

**Why no external dependencies?**
The engine uses only the C++ standard library. This keeps the build simple, demonstrates STL proficiency, and ensures the benchmark measures algorithm performance rather than library overhead.

## License

MIT
