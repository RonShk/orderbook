//
// Created by ronshk on 11/30/26.
//
#include <fstream>

#include "order.hpp"
#include "order_io.hpp"
#include <iostream>
#include "message.hpp"

int main(int argc, char* argv[]) {
    if (argc < 3) {
        std::cerr << "Usage " << argv[0] << "<input-file> <output-file>" << '\n';
        return 1;
    }

    std::vector<Command> commands;
    if (!read_commands(argv[1], commands)) {
        return 1;
    }

    std::ofstream out(argv[2], std::ios::binary); // opens a file in binary mode

    for (const auto&[type, order] : commands) {
        Message msg{};   // all 16 bytes start at 0, padding included
        const auto&[quantity, price, id, side] = order;

        switch (type) {
            case CommandType::Add:
                msg.type = MsgType::Add;
                msg.side = side;
                msg.id = id;
                msg.quantity = quantity;
                msg.price = price;
                break;
            case CommandType::Cancel:
                msg.type = MsgType::Cancel;
                msg.id = id;   // side, quantity, price stay 0
                break;
            case CommandType::Modify:
                msg.type = MsgType::Modify;
                msg.id = id;
                msg.quantity = quantity;
                msg.price = price;   // side stays 0
                break;
        }

        out.write(reinterpret_cast<const char*>(&msg), sizeof(msg));
    }

    if (!out) {
        std::cerr << "error: failed while writing " << argv[2] << '\n';
        return 1;
    }

    std::cout << "wrote " << commands.size() << " messages ("
              << commands.size() * sizeof(Message) << " bytes) to " << argv[2] << '\n';
    return 0;
}