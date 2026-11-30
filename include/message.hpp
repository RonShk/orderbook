//
// Created by ronshk on 11/30/26.
//

#pragma once
#include "order.hpp"
#include <cstddef>
#include <string>
#include <vector>

enum class MsgType : uint8_t {
    Add, Cancel, Modify
};

struct Message {
    MsgType type;
    Side side;
    uint8_t pad[2];
    uint32_t id;
    uint32_t quantity;
    uint32_t price;
};


static_assert(sizeof(Message) == 16);
static_assert(offsetof(Message, id) == 4);
static_assert(offsetof(Message, quantity) == 8);
static_assert(offsetof(Message, price) == 12);

// Reads a binary file made by convert, 16 bytes (one Message) at a time, into
// commands. Fields are in the machine's byte order, with no header. Prints the
// problem to stderr and returns false if the file can't be opened, a type or side
// byte is unknown, or the last message is cut short.
bool read_messages(const std::string& path, std::vector<Command>& commands);
