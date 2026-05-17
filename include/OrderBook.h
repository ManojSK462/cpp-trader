#pragma once

#include "Order.h"
#include "Trade.h"

#include <deque>
#include <functional>
#include <map>
#include <optional>
#include <unordered_map>
#include <utility>
#include <vector>

namespace engine {

class OrderBook {
public:
    void add(Order order);
    bool cancel(uint64_t order_id);

    std::optional<Order> best_bid() const;
    std::optional<Order> best_ask() const;

    std::size_t bid_depth() const;
    std::size_t ask_depth() const;
    std::size_t order_count() const;

    // Consume the front order at the best bid/ask. Returns false if empty.
    bool consume_best_bid(uint64_t fill_qty);
    bool consume_best_ask(uint64_t fill_qty);

private:
    // Bids: highest price first
    std::map<double, std::deque<Order>, std::greater<double>> bids_;
    // Asks: lowest price first
    std::map<double, std::deque<Order>> asks_;
    // O(1) lookup for cancellation
    std::unordered_map<uint64_t, std::pair<Side, double>> order_index_;
};

}  // namespace engine
