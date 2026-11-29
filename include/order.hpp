#pragma once
#include <vector>
#include <cstdint>



struct Trade {
    uint32_t buyID;
    uint32_t sellID;
    uint32_t priceTradedAt;
    uint32_t quantityTradedAt;
};

enum class Side : uint8_t {
    Buy, Sell
};

struct Order {
    uint32_t quantity;
    uint32_t price;
    uint32_t id;
    Side side;
};

// The checksum folds in the numeric values of these two enums, so don't reorder them.
// New values go at the end so the existing results keep their numbers.
enum class CancelState : uint8_t {
    Canceled, NotFound
};

enum class ModifyState : uint8_t {
    Modified, NotFound, Rejected, Cancelled, NoChange
};

struct ModifyResult {
    ModifyState status{};
    std::vector<Trade> trades{};
};

enum class CommandType : uint8_t {
    Add, Cancel, Modify
};

// One line of an input file.
// Add:    order is the new order.
// Cancel: order.id and order.side name the order; price and quantity are unused.
// Modify: order.id and order.side name the order; price and quantity are the new values.
struct Command {
    CommandType type{};
    Order order{};
};

constexpr uint32_t NONE = UINT32_MAX;

struct PriceLevel {
    uint32_t head = NONE;
    uint32_t tail = NONE;
};

//needs to hold an order type and prev and next
struct OrderNode {
    Order ord{};
    uint32_t prev = NONE;
    uint32_t next = NONE;
};