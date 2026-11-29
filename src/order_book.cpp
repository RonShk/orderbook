#include "../include/order_book.hpp"
#include <vector> 
#include <algorithm>
#include <iostream>
#include <iomanip>



OrderBook::OrderBook() : bidLevels(NUM_LEVELS), askLevels(NUM_LEVELS), slot_of(1'000'000, NONE) {
    pool.reserve(10'000'000);
    free_slots.reserve(10'000'000);
}

uint32_t OrderBook::findNextBestAsk(const uint32_t prevBest) const {
    for (uint32_t i = prevBest + 1; i < NUM_LEVELS; i++) {
        if (askLevels[i].head != NONE) {
            return i;
        }
    }

    return NONE;
}

uint32_t OrderBook::findNextBestBid(const uint32_t prevBest) const {
    for (uint32_t i = prevBest; i-- > 0; ) {
        if (bidLevels[i].head != NONE) {
            return i;
        }
    }

    return NONE;
}

void OrderBook::fill_sell_order(Order order) {
    // we need to fill the sell order against the buy order
    while (best_bid != NONE && best_bid + MIN_PRICE >= order.price && order.quantity > 0) {
        const uint32_t slot = bidLevels[best_bid].head;
        OrderNode& restingOrderNode = pool[slot];
        Order& restingOrderToMatch = restingOrderNode.ord;
        const uint32_t qtyToFill = std::min(restingOrderToMatch.quantity, order.quantity);
        Trade trade{restingOrderToMatch.id, order.id, restingOrderToMatch.price, qtyToFill};

        trades.push_back(trade);

        order.quantity -= qtyToFill;
        restingOrderToMatch.quantity -= qtyToFill;

        // updates the priceLevel and the best_bid (finding a new best bid)
        if (restingOrderToMatch.quantity == 0) {
            bidLevels[best_bid].head = restingOrderNode.next;

            if (bidLevels[best_bid].head != NONE) { //if head == NONE there are no more orders at this price
                pool[bidLevels[best_bid].head].prev = NONE; // New head now has a prev of none
            } else {
                bidLevels[best_bid].tail = NONE; // No orders left at this level
                best_bid = findNextBestBid(best_bid); //finding next best bid
            }

            slot_of[restingOrderToMatch.id] = NONE; //updating the slot_of the pool id
            free_slots.push_back(slot); //pushing back the old slot (before we updated it) so that the order
            //that was filled is now put into the free_slots
        }
    }

    if (order.quantity != 0) {
        insert_resting_order(order);
    }
}

void OrderBook::fill_buy_order(Order order) {
    // we need to fill the buy order against the sell order
    while (best_ask != NONE && best_ask + MIN_PRICE <= order.price && order.quantity > 0) {
        const uint32_t slot = askLevels[best_ask].head;
        OrderNode& restingOrderNode = pool[slot];
        Order& restingOrderToMatch = restingOrderNode.ord;
        const uint32_t qtyToFill = std::min(restingOrderToMatch.quantity, order.quantity);
        Trade trade{order.id, restingOrderToMatch.id, restingOrderToMatch.price, qtyToFill};
        trades.push_back(trade);

        order.quantity -= qtyToFill;
        restingOrderToMatch.quantity -= qtyToFill;

        // updates the priceLevel and the best_ask (finding a new best ask)
        if (restingOrderToMatch.quantity == 0) {
            askLevels[best_ask].head = restingOrderNode.next;

            if (askLevels[best_ask].head != NONE) { //if head == NONE there are no more orders at this price
                pool[askLevels[best_ask].head].prev = NONE; // New head now has a prev of none
            } else {
                askLevels[best_ask].tail = NONE; // No orders left at this level
                best_ask = findNextBestAsk(best_ask); //finding next best ask
            }

            slot_of[restingOrderToMatch.id] = NONE; //updating the slot_of the pool id
            free_slots.push_back(slot); //pushing back the old slot (before we updated it) so that the order
            //that was filled is now put into the free_slots
        }
    }

    if (order.quantity != 0) {
        insert_resting_order(order);
    }

} //internal functions

//places a resting order in the book (was not able to get filled)
void OrderBook::insert_resting_order(const Order& order) {
    uint32_t slot;
    auto& levels = (order.side == Side::Buy) ? bidLevels : askLevels;
    const uint32_t idx = order.price - MIN_PRICE;
    auto&[head, tail] = levels[idx];

    if (!free_slots.empty()) {
        slot = free_slots.back();
        free_slots.pop_back();
    } else {
        slot = static_cast<uint32_t>(pool.size());
        pool.emplace_back();
    }

    auto&[ord, prev, next] = pool[slot];
    ord = order;
    next = NONE;
    //currently tail is the last price so adding a new node means prev is tail
    prev = tail;

    if (tail != NONE) {
        pool[tail].next = slot;
    } else {
        head = slot;
    }
    tail = slot;

    if (order.id >= slot_of.size()) {
        slot_of.resize(order.id + 1, NONE);
    }
    slot_of[order.id] = slot;

    if (order.side == Side::Buy) {
        if (best_bid == NONE || idx > best_bid) {
            best_bid = idx;
        }
    } else {
        if (best_ask == NONE || idx < best_ask) {
            best_ask = idx;
        }
    }

}

const std::vector<Trade>& OrderBook::add_order(const Order& order) {
    trades.clear();
    if (order.price < MIN_PRICE || order.price > MAX_PRICE) {
        return trades;
    }
    order.side == Side::Buy ? fill_buy_order(order) : fill_sell_order(order);

    return trades;
};

ModifyResult OrderBook::modify_order(const uint32_t orderId, const uint32_t newPrice, const uint32_t newQuantity) {
    //quantity goes down same price -> in place change quantity
    //quantity goes up same price -> go to the back (cancel order then new order)
    //new quantity is 0 -> cancel order
    //same quantity same price -> no-op
    //price change -> cancel then add


    if (orderId >= slot_of.size() || slot_of[orderId] == NONE) {
        return {ModifyState::NotFound, {}};
    }

    const uint32_t slot = slot_of[orderId]; // the slot of the orderId in the pool
    auto&[ord, prev, next] = pool[slot]; // the actual object in the pool at that slot val

    if (newPrice > MAX_PRICE || newPrice < MIN_PRICE) {
        return {ModifyState::Rejected, {}};
    }

    if (newQuantity == 0) {
        cancel_order(orderId);
        return {ModifyState::Cancelled, {}};
    }

    if (newPrice == ord.price && newQuantity == ord.quantity) {
        return {ModifyState::NoChange, {}};
    }

    if (newPrice == ord.price && newQuantity < ord.quantity) {
        ord.quantity = newQuantity;
        return {ModifyState::Modified, {}};
    }

    const Order newOrder{newQuantity, newPrice, orderId, ord.side};
    cancel_order(orderId);
    add_order(newOrder);

    return {ModifyState::Modified, trades};

}

CancelState OrderBook::cancel_order(const uint32_t orderId) {
    if (orderId >= slot_of.size() || slot_of[orderId] == NONE) {
        return CancelState::NotFound;
    }

    const uint32_t slot = slot_of[orderId];
    auto&[ord, prev, next] = pool[slot];

    auto& levels = ord.side == Side::Buy ? bidLevels : askLevels;
    const uint32_t idx = ord.price - MIN_PRICE;
    auto&[head, tail] = levels[idx];

    if (prev != NONE) {
        pool[prev].next = next; // the next of the previous node now skips over the current node
    } else {
        head = next;
    }

    if (next != NONE) {
        pool[next].prev = prev;
    } else {
        tail = prev;
    }

    if (head == NONE) {
        if (ord.side == Side::Buy && idx == best_bid) best_bid = findNextBestBid(best_bid);
        if (ord.side == Side::Sell && idx == best_ask) best_ask = findNextBestAsk(best_ask);
    }

    slot_of[orderId] = NONE;
    free_slots.push_back(slot);
    return CancelState::Canceled;

}



void OrderBook::print_order_book() const {
    auto print_order = [](const Order& o) {
        std::cout << "  " << o.price / 100 << '.'
                  << std::setw(2) << std::setfill('0') << o.price % 100
                  << std::setfill(' ') << "  x " << o.quantity << '\n';
    };

    std::cout << "ASKS\n";
    if (best_ask != NONE) {
        // highest price first, down to the best ask
        for (uint32_t i = NUM_LEVELS; i-- > best_ask; ) {
            // newest first within a price, to match v1's vector order
            for (uint32_t s = askLevels[i].tail; s != NONE; s = pool[s].prev) {
                print_order(pool[s].ord);
            }
        }
    }

    std::cout << "--- spread ---\n";

    std::cout << "BIDS\n";
    if (best_bid != NONE) {
        // best bid first, down to the lowest price
        for (uint32_t i = best_bid + 1; i-- > 0; ) {
            // oldest first within a price, to match v1's rbegin() order
            for (uint32_t s = bidLevels[i].head; s != NONE; s = pool[s].next) {
                print_order(pool[s].ord);
            }
        }
    }
}