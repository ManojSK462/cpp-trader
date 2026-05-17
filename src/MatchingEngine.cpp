#include "MatchingEngine.h"

#include <algorithm>
#include <chrono>

namespace engine {

std::vector<Trade> MatchingEngine::process(Order order) {
    if (order.type == OrderType::CANCEL) {
        book_.cancel(order.id);
        return {};
    }

    if (order.side == Side::BUY) {
        return match_buy(order);
    } else {
        return match_sell(order);
    }
}

std::vector<Trade> MatchingEngine::match_buy(Order& order) {
    std::vector<Trade> trades;

    while (order.quantity > 0) {
        auto best = book_.best_ask();
        if (!best.has_value()) break;

        // Limit orders only match if price crosses
        if (order.type == OrderType::LIMIT && order.price < best->price) break;

        uint64_t fill_qty = std::min(order.quantity, best->quantity);

        trades.push_back(Trade{
            order.id,
            best->id,
            best->price,
            fill_qty,
            make_timestamp()
        });

        order.quantity -= fill_qty;
        book_.consume_best_ask(fill_qty);
        ++trade_count_;
    }

    // Unmatched remainder rests in book (limit orders only)
    if (order.quantity > 0 && order.type == OrderType::LIMIT) {
        book_.add(order);
    }

    return trades;
}

std::vector<Trade> MatchingEngine::match_sell(Order& order) {
    std::vector<Trade> trades;

    while (order.quantity > 0) {
        auto best = book_.best_bid();
        if (!best.has_value()) break;

        if (order.type == OrderType::LIMIT && order.price > best->price) break;

        uint64_t fill_qty = std::min(order.quantity, best->quantity);

        trades.push_back(Trade{
            best->id,
            order.id,
            best->price,
            fill_qty,
            make_timestamp()
        });

        order.quantity -= fill_qty;
        book_.consume_best_bid(fill_qty);
        ++trade_count_;
    }

    if (order.quantity > 0 && order.type == OrderType::LIMIT) {
        book_.add(order);
    }

    return trades;
}

uint64_t MatchingEngine::make_timestamp() const {
    using namespace std::chrono;
    return duration_cast<nanoseconds>(
        high_resolution_clock::now().time_since_epoch()
    ).count();
}

}  // namespace engine
