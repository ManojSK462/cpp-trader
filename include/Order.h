#pragma once

#include <cstdint>

namespace engine {

enum class Side : uint8_t { BUY, SELL };
enum class OrderType : uint8_t { LIMIT, MARKET, CANCEL };

struct Order {
    uint64_t id;
    Side side;
    OrderType type;
    double price;
    uint64_t quantity;
    uint64_t timestamp;
};

}  // namespace engine
