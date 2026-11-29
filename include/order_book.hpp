#pragma once 
#include <vector>
#include "order.hpp"

constexpr uint32_t MIN_PRICE = 9000;
constexpr uint32_t MAX_PRICE = 11000;
constexpr uint32_t NUM_LEVELS = MAX_PRICE - MIN_PRICE + 1;

class OrderBook {
private:

    std::vector<PriceLevel> bidLevels;
    std::vector<PriceLevel> askLevels;
    std::vector<OrderNode> pool;
    std::vector<uint32_t> slot_of;
    std::vector<uint32_t> free_slots;
    //stores a level index not a direct price add min_price to print
    uint32_t best_bid = NONE;
    uint32_t best_ask = NONE;

    std::vector<Trade> trades; //list of all trades.


    void fill_buy_order(Order order);
    void fill_sell_order(Order order);
    void insert_resting_order(const Order& order);
    [[nodiscard]] uint32_t findNextBestAsk(uint32_t prevBest) const;
    [[nodiscard]] uint32_t findNextBestBid(uint32_t prevBest) const;

public:
    OrderBook();
    const std::vector<Trade>& add_order(const Order& order);
    void print_order_book() const;
    ModifyResult modify_order(uint32_t orderId, uint32_t newPrice, uint32_t newQuantity);
    CancelState cancel_order(uint32_t orderId);

};
