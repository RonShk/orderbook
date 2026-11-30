#include "message.hpp"

#include <iostream>
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
#include <cstring>

namespace {
    struct FdCloser {
        int fd;
        explicit FdCloser(int f) : fd(f) {}
        ~FdCloser() { ::close(fd);}
        FdCloser(const FdCloser&) = delete;
        FdCloser& operator=(const FdCloser&) = delete;
    };
}

bool read_messages(const std::string& path, std::vector<Command>& commands) {
    const int fd = ::open(path.c_str(), O_RDONLY | O_CLOEXEC);
    if (fd < 0) {
        std::cerr << "Error opening file " << path << ": " << std::strerror(errno) << '\n';
        return false;
    }
    const FdCloser closer(fd);
    constexpr std::size_t BUFFER_SIZE = 64 * 1024;
    std::vector<std::byte> buffer(BUFFER_SIZE);
    std::size_t leftover = 0;


    while (true) {
        const ssize_t n = ::read(fd, buffer.data() + leftover, buffer.size() - leftover); // n is how many bytes read put into buffer

        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            std::cerr << "Error reading file " << path << ": " << std::strerror(errno) << '\n';
            return false;
        }

        if (n == 0) {
            break; //end of file
        }
        const auto available = leftover + static_cast<std::size_t>(n);
        std::size_t pos = 0;
        for (; pos + sizeof(Message) <= available; pos += sizeof(Message)) {
            Message msg{};
            std::memcpy(&msg, buffer.data() + pos, sizeof(Message));
            Command command{};
            if (msg.side != Side::Buy && msg.side != Side::Sell) {
                std::cerr << "Bad side in " << path << '\n';
                return false;
            }
            switch (msg.type) {
                case MsgType::Add:
                    command.type = CommandType::Add;
                    command.order.side = msg.side;
                    break;
                case MsgType::Cancel:
                    command.type = CommandType::Cancel;
                    break;
                case MsgType::Modify:
                    command.type = CommandType::Modify;
                    break;
                default:
                    std::cerr << "Bad message type in " << path << '\n';
                    return false;
            }
            command.order.price = msg.price;
            command.order.quantity = msg.quantity;
            command.order.id = msg.id;
            commands.push_back(command);
        }
        leftover = available - pos;
        std::memmove(buffer.data(), buffer.data() + pos, leftover);
    }

    if (leftover != 0) {
        std::cerr << "Truncated message at the end of " << path << '\n';
        return false;
    }
    return true;
}
