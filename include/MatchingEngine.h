#pragma once

#include "Order.h"
#include "OrderBook.h"
#include "Trade.h"

#include <vector>

namespace engine {

class MatchingEngine {
public:
    // Process an incoming order. Returns any trades generated.
    std::vector<Trade> process(Order order);

    const OrderBook& book() const { return book_; }
    uint64_t total_trades() const { return trade_count_; }

private:
    std::vector<Trade> match_buy(Order& order);
    std::vector<Trade> match_sell(Order& order);
    uint64_t make_timestamp() const;

    OrderBook book_;
    uint64_t trade_count_ = 0;
};

}  // namespace engine
