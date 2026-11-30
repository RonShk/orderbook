#include <sys/socket.h>   // socket, connect, send
#include <netinet/in.h>   // sockaddr_in, htons
#include <arpa/inet.h>    // inet_pton
#include <cstdio>         // perror
#include <cstring>        // strlen
#include <iostream>
#include "socket.hpp"

int main() {
    Socket conn(::socket(AF_INET, SOCK_STREAM, 0));

    if (!conn.valid()) {
        perror("socket");
        return 1;
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(9000);
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);

    if (connect(conn.get(), reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == -1) {
        perror("connect");
        return 1;
    }

    const char* msg = "hello";
    ssize_t sent = send(conn.get(), msg, std::strlen(msg), 0);
    if (sent == -1) {
        perror("send");
        return 1;
    }
    std::cout << "Sent " << sent << " bytes" << '\n';

    return 0;
}