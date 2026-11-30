#pragma once


class FileDescriptor {
    int fd = -1;

public:
    FileDescriptor() = default;
    explicit FileDescriptor(int fd);
    ~FileDescriptor();

    FileDescriptor(const FileDescriptor& soc) = delete;
    FileDescriptor& operator=(const FileDescriptor& soc) = delete;

    FileDescriptor(FileDescriptor&& other) noexcept;
    FileDescriptor& operator=(FileDescriptor&& other) noexcept;

    [[nodiscard]] int get() const;
    [[nodiscard]] bool valid() const;

};



