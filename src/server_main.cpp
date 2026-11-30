#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <cerrno>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <vector>

#include "file_descriptor.hpp"
#include "message.hpp"
#include "order.hpp"
#include "order_book.hpp"
#include "report.hpp"

// Create a TCP socket listening on 127.0.0.1:port.
// Returns the listening socket, or an empty FileDescriptor on failure.
static FileDescriptor setup_server_networking(const uint16_t port) {
    FileDescriptor listener(::socket(AF_INET, SOCK_STREAM, 0));
    if (!listener.valid()) {
        perror("socket");
        return FileDescriptor{};
    }

    constexpr int on = 1;
    if (setsockopt(listener.get(), SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on)) == -1) {
        perror("setsockopt");
        return FileDescriptor{};
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);

    if (bind(listener.get(), reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == -1) {
        perror("bind");
        return FileDescriptor{};
    }

    if (listen(listener.get(), 16) == -1) {
        perror("listen");
        return FileDescriptor{};
    }

    return listener;
}

// Runs every complete 16-byte message in data[0..len) through the book.
// Sets consumed to how many bytes were used (always a multiple of 16).
// Returns false if a message is invalid.
static bool process_messages(const std::byte* data, const std::size_t len,
                             OrderBook& book, RunStats& stats, std::size_t& consumed) {
    std::size_t pos = 0;
    for (; pos + sizeof(Message) <= len; pos += sizeof(Message)) {
        Message msg{};
        std::memcpy(&msg, data + pos, sizeof(Message));

        if (msg.side != Side::Buy && msg.side != Side::Sell) {
            std::cerr << "bad side in message at byte " << pos << '\n';
            return false;
        }

        switch (msg.type) {
            case MsgType::Add: {
                ++stats.orders;
                const Order order{msg.quantity, msg.price, msg.id, msg.side};
                for (const Trade& trade : book.add_order(order)) {
                    record_trade(stats, trade);
                }
                break;
            }
            case MsgType::Cancel: {
                const CancelState state = book.cancel_order(msg.id);
                record_cancel(stats, msg.id, state);
                break;
            }
            case MsgType::Modify: {
                const auto [status, trades] = book.modify_order(msg.id, msg.price, msg.quantity);
                record_modify(stats, msg.id, status);
                for (const Trade& trade : trades) {
                    record_trade(stats, trade);
                }
                break;
            }
            default:
                std::cerr << "bad message type in message at byte " << pos << '\n';
                return false;
        }
    }
    consumed = pos;
    return true;
}

int main() {
    const FileDescriptor listener = setup_server_networking(9000);
    std::chrono::duration<double> process_seconds{0};

    if (!listener.valid()) {
        return 1;   // setup_server_networking already printed why
    }
    std::cout << "listening on 127.0.0.1:9000\n";

    const FileDescriptor client(::accept(listener.get(), nullptr, nullptr));
    if (!client.valid()) {
        perror("accept");
        return 1;
    }
    std::cout << "client connected\n";

    // built before the timer starts, so its setup isn't counted
    OrderBook book;
    RunStats stats;

    constexpr std::size_t BUFFER_SIZE = 64 * 1024;
    std::vector<std::byte> buffer(BUFFER_SIZE);
    std::size_t leftover = 0;   // bytes of a partial message kept at the front of buffer

    const auto start = std::chrono::steady_clock::now();

    while (true) {
        const ssize_t n = recv(client.get(), buffer.data() + leftover,
                               buffer.size() - leftover, 0);
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            perror("recv");
            return 1;
        }
        if (n == 0) {
            break;   // client hung up: no more data will come
        }

        const std::size_t available = leftover + static_cast<std::size_t>(n);
        std::size_t consumed = 0;
        const auto t0 = std::chrono::steady_clock::now();
        const bool ok = process_messages(buffer.data(), available, book, stats, consumed);
        process_seconds += std::chrono::steady_clock::now() - t0;
        if (!ok) {
            return 1;
        }

        // keep the unfinished message (fewer than 16 bytes) for the next recv
        leftover = available - consumed;
        std::memmove(buffer.data(), buffer.data() + consumed, leftover);
    }

    const auto end = std::chrono::steady_clock::now();
    const std::chrono::duration<double> seconds = end - start;

    if (leftover != 0) {
        std::cerr << "truncated message at end of stream (" << leftover << " bytes)\n";
        return 1;
    }

    print_summary(stats);
    std::cerr << "server_seconds " << seconds.count() << '\n'
          << "process_seconds " << process_seconds.count() << std::endl;
    return 0;
}