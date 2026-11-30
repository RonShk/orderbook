#include "socket.hpp"
#include <unistd.h>
#include <utility>

Socket::~Socket() {
    if (valid()) {
        ::close(fileDescriptor);
    }
}

Socket::Socket(const int fd) : fileDescriptor(fd) {}

Socket::Socket(Socket &&other) noexcept
    : fileDescriptor(std::exchange(other.fileDescriptor, -1)) {}
    //sets fileDescriptor to other.fileDescriptor and sets other.fd to -1

Socket& Socket::operator=(Socket &&other) noexcept {
    if (this == &other) { //this is an address and &other is an address so if they are the same just return what we have
        //stops a = std::move(a)
        return *this;
    }

    if (valid()) {
        ::close(fileDescriptor);
    }

    fileDescriptor = other.fileDescriptor;
    other.fileDescriptor = -1;

    return *this;
}

int Socket::get() const {
    return fileDescriptor;
}

bool Socket::valid() const {
    return fileDescriptor != -1;
}

