#include <chrono>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include "message.hpp"
#include "order.hpp"
#include "order_book.hpp"
#include "order_io.hpp"
#include "report.hpp"

// usage: orderbook <binary-file> [--print-trades] [--print-book]
// stdout: (optional trades and cancel/modify results), summary, checksum, (optional book)
// stderr: match_seconds (running the commands) and total_seconds (parsing + matching), printed for every
//         completed run whatever the flags, so stdout stays identical between runs
int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "usage: " << argv[0] << " <binary-file> [--print-trades] [--print-book]\n";
        return 1;
    }

    bool printTrades = false;
    bool printBook = false;
    for (int i = 2; i < argc; i++) {
        if (const std::string flag = argv[i]; flag == "--print-trades") {
            printTrades = true;
        } else if (flag == "--print-book") {
            printBook = true;
        } else {
            std::cerr << "unknown flag: " << flag << '\n';
            return 1;
        }
    }

    // built before the timers start, so its setup isn't counted in either time
    OrderBook book;
    std::vector<Command> commands;

    const auto total_start = std::chrono::steady_clock::now();
    if (!read_messages(argv[1], commands)) {
        return 1;
    }

    RunStats stats;
    std::ostringstream log;   // only written with --print-trades, printed after timing stops

    const auto record_trades = [&](const std::vector<Trade>& trades) {
        for (const Trade& trade : trades) {
            record_trade(stats, trade);
            if (printTrades) {
                log << trade << '\n';
            }
        }
    };

    const auto match_start = std::chrono::steady_clock::now();
    for (const auto&[type, order] : commands) {
        const Order& ord = order;

        switch (type) {
            case CommandType::Add: {
                ++stats.orders;
                record_trades(book.add_order(ord));
                break;
            }
            case CommandType::Cancel: {
                const CancelState state = book.cancel_order(ord.id);
                record_cancel(stats, ord.id, state);
                if (printTrades) {
                    log << "CANCEL id=" << ord.id << ' ' << state << '\n';
                }
                break;
            }
            case CommandType::Modify: {
                const auto [status, trades] = book.modify_order(ord.id, ord.price, ord.quantity);
                record_modify(stats, ord.id, status);
                if (printTrades) {
                    log << "MODIFY id=" << ord.id << ' ' << status << '\n';
                }
                record_trades(trades);
                break;
            }
        }
    }
    const auto end = std::chrono::steady_clock::now();
    const std::chrono::duration<double> match_seconds = end - match_start;
    const std::chrono::duration<double> total_seconds = end - total_start;

    if (printTrades) {
        std::cout << log.str();
    }
    print_summary(stats);
    if (printBook) {
        book.print_order_book();
    }
    std::cerr << "match_seconds " << match_seconds.count() << '\n'
              << "total_seconds " << total_seconds.count() << std::endl;

    return 0;
}
