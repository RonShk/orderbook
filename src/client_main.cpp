#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <cstdio>
#include <fcntl.h>
#include <iostream>
#include <vector>
#include <unistd.h>
#include <cerrno>
#include <cstdint>
#include <cstddef>
#include <string>
#include "file_descriptor.hpp"


static FileDescriptor connect_to_server(const uint16_t port) {
    //set up the tcp connection
    FileDescriptor conn(::socket(AF_INET, SOCK_STREAM, 0));

    if (!conn.valid()) {
        perror("socket");
        return FileDescriptor{};
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);

    if (connect(conn.get(), reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == -1) {
        perror("connect");
        return FileDescriptor{};
    }

    return conn;
}


static bool send_chunk_data(const int socketFD, const std::byte* data, const size_t len) { //sends chunk data to server
    size_t total = 0;

    while (total < len) {
        const auto n = send(socketFD, data + total, len - total, MSG_NOSIGNAL);
        if (n == -1) {
            if (errno == EINTR) {
                continue;
            }
            perror("send");
            return false;
        }

        total += static_cast<size_t>(n);
    }


    return true;

}

static bool read_chunk_data(const int socketFD, const std::string& path) { //gets a chunk into a buffer and gives passes to send
    const FileDescriptor orderFileFD(::open(path.c_str(), O_RDONLY | O_CLOEXEC));
    if (!orderFileFD.valid()) {
        perror("open");
        return false;
    }
    constexpr std::size_t BUFFER_SIZE = 64 * 1024;
    std::vector<std::byte> buffer(BUFFER_SIZE);

    while (true) {
        const ssize_t bytes = ::read(orderFileFD.get(), buffer.data(), buffer.size());
        if (bytes < 0) {
            if (errno == EINTR) {
                continue;
            }

            perror("read");
            return false;
        }

        if (bytes == 0) {
            break;
        }

        if (!send_chunk_data(socketFD, buffer.data(), static_cast<size_t>(bytes))) {
            return false;
        }
    }

    return true;
}

int main(const int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage " << argv[0] << " <input-binary-file>" << '\n';
        return 1;
    }

    const FileDescriptor connection = connect_to_server(9000);  //get the socket data to server
    if (!connection.valid()) {
        return 1;
    }

    if (!read_chunk_data(connection.get(), argv[1])) {
        return 1;
    }

    return 0;
}