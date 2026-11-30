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
        src/gen.cpp
        src/order_io.cpp)

add_executable(convert
    src/convert.cpp
    src/order_io.cpp)


foreach(target orderbook gen convert)
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wconversion -Wsign-compare)

    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        target_compile_options(${target} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
        target_link_options(${target} PRIVATE -fsanitize=address,undefined)
    endif()
endforeach()