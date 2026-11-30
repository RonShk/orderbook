#pragma once


class Socket {
    int fileDescriptor = -1;

public:
    Socket() = default;
    explicit Socket(int fd);
    ~Socket();

    Socket(const Socket& soc) = delete;
    Socket& operator=(const Socket& soc) = delete;

    Socket(Socket&& other) noexcept;
    Socket& operator=(Socket&& other) noexcept;

    [[nodiscard]] int get() const;
    [[nodiscard]] bool valid() const;

};



