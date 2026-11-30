#include "file_descriptor.hpp"
#include <unistd.h>
#include <utility>

FileDescriptor::~FileDescriptor() {
    if (valid()) {
        ::close(fd);
    }
}

FileDescriptor::FileDescriptor(const int fd) : fd(fd) {}

FileDescriptor::FileDescriptor(FileDescriptor &&other) noexcept
    : fd(std::exchange(other.fd, -1)) {}
    //sets fileDescriptor to other.fileDescriptor and sets other.fd to -1

FileDescriptor& FileDescriptor::operator=(FileDescriptor &&other) noexcept {
    if (this == &other) { //this is an address and &other is an address so if they are the same just return what we have
        //stops a = std::move(a)
        return *this;
    }

    if (valid()) {
        ::close(fd);
    }

    fd = other.fd;
    other.fd = -1;

    return *this;
}

int FileDescriptor::get() const {
    return fd;
}

bool FileDescriptor::valid() const {
    return fd != -1;
}

