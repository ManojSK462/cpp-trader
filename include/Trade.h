#pragma once

#include <cstdint>

namespace engine {

struct Trade {
    uint64_t buy_order_id;
    uint64_t sell_order_id;
    double price;
    uint64_t quantity;
    uint64_t timestamp;
};

}  // namespace engine
