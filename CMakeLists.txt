cmake_minimum_required(VERSION 4.4)
project(orderbook)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(include)

add_executable(orderbook
        src/main.cpp
        src/message.cpp
        src/order_book.cpp
        src/order_io.cpp
        src/report.cpp)

add_executable(gen
        src/order_file_generation_tools/gen.cpp
        src/order_io.cpp)

add_executable(convert
        src/order_file_generation_tools/convert.cpp
    src/order_io.cpp)

add_executable(server
        src/server.cpp
        src/server_main.cpp
        src/file_descriptor.cpp
        include/file_descriptor.hpp
        src/order_book.cpp)

add_executable(client
        src/client_main.cpp
        src/file_descriptor.cpp)


foreach(target orderbook gen convert client server)
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wconversion -Wsign-compare)

    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        target_compile_options(${target} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(${target} PRIVATE -fsanitize=address,undefined)
    endif()
endforeach()