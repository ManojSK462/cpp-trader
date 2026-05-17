#include "OrderBook.h"

namespace engine {

void OrderBook::add(Order order) {
    order_index_[order.id] = {order.side, order.price};

    if (order.side == Side::BUY) {
        bids_[order.price].push_back(order);
    } else {
        asks_[order.price].push_back(order);
    }
}

bool OrderBook::cancel(uint64_t order_id) {
    auto it = order_index_.find(order_id);
    if (it == order_index_.end()) return false;

    auto [side, price] = it->second;
    order_index_.erase(it);

    if (side == Side::BUY) {
        auto level_it = bids_.find(price);
        if (level_it == bids_.end()) return false;

        auto& queue = level_it->second;
        for (auto q_it = queue.begin(); q_it != queue.end(); ++q_it) {
            if (q_it->id == order_id) {
                queue.erase(q_it);
                if (queue.empty()) bids_.erase(level_it);
                return true;
            }
        }
    } else {
        auto level_it = asks_.find(price);
        if (level_it == asks_.end()) return false;

        auto& queue = level_it->second;
        for (auto q_it = queue.begin(); q_it != queue.end(); ++q_it) {
            if (q_it->id == order_id) {
                queue.erase(q_it);
                if (queue.empty()) asks_.erase(level_it);
                return true;
            }
        }
    }

    return false;
}

std::optional<Order> OrderBook::best_bid() const {
    if (bids_.empty()) return std::nullopt;
    const auto& queue = bids_.begin()->second;
    if (queue.empty()) return std::nullopt;
    return queue.front();
}

std::optional<Order> OrderBook::best_ask() const {
    if (asks_.empty()) return std::nullopt;
    const auto& queue = asks_.begin()->second;
    if (queue.empty()) return std::nullopt;
    return queue.front();
}

std::size_t OrderBook::bid_depth() const { return bids_.size(); }
std::size_t OrderBook::ask_depth() const { return asks_.size(); }

std::size_t OrderBook::order_count() const { return order_index_.size(); }

bool OrderBook::consume_best_bid(uint64_t fill_qty) {
    if (bids_.empty()) return false;

    auto level_it = bids_.begin();
    auto& queue = level_it->second;
    if (queue.empty()) return false;

    auto& front = queue.front();
    if (fill_qty >= front.quantity) {
        order_index_.erase(front.id);
        queue.pop_front();
        if (queue.empty()) bids_.erase(level_it);
    } else {
        front.quantity -= fill_qty;
    }
    return true;
}

bool OrderBook::consume_best_ask(uint64_t fill_qty) {
    if (asks_.empty()) return false;

    auto level_it = asks_.begin();
    auto& queue = level_it->second;
    if (queue.empty()) return false;

    auto& front = queue.front();
    if (fill_qty >= front.quantity) {
        order_index_.erase(front.id);
        queue.pop_front();
        if (queue.empty()) asks_.erase(level_it);
    } else {
        front.quantity -= fill_qty;
    }
    return true;
}

}  // namespace engine
