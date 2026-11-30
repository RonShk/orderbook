#include <sys/socket.h>
#include "file_descriptor.hpp"
#include <netinet/in.h>
#include <arpa/inet.h>
#include <cstdio>
#include <iostream>


int main() {
    FileDescriptor listener(::socket(AF_INET, SOCK_STREAM, 0));

    if (!listener.valid()) {
        perror("socket");
        return 1;
    }

    constexpr int on = 1;
    if (setsockopt(listener.get(), SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on)) == -1) {
        perror("setsockopt");
        return 1;
    }


    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(9000);
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);

    if (bind(listener.get(), reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == -1) {
        perror("bind");
        return 1;
    }

    if (listen(listener.get(), 16) == -1) {
        perror("listen");
        return 1;
    }

    std::cout << "listening on 127.0.0.1:9000" << '\n';

    FileDescriptor client(::accept(listener.get(), nullptr, nullptr));
    if (!client.valid()) {
        perror("accept");
        return 1;
    }

    std::cout << "Client connected" << '\n';

    char buf[1024];
    while (true) {
        ssize_t n = recv(client.get(), buf, sizeof(buf), 0);
        if (n > 0) {
            std::cout << "got " << n << " bytes: ";
            std::cout.write(buf, n);
            std::cout << '\n';
        } else if (n == 0) {
            std::cout << "client hung up" << '\n';
            break;
        } else {
            perror("recv");
            break;
        }

    }

    return 0;
}