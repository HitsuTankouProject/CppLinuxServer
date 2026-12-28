#pragma once

#include <array>
#include <cstddef>
#include <deque>

inline constexpr std::size_t tcpReceiveBlockSize = 32 * 1024;

struct TCPReceiveBlock
{
    std::array<char, tcpReceiveBlockSize> data;

    std::size_t readIndex = 0;
    std::size_t writeIndex = 0;
};

struct TCPReceiveBuffer
{
    std::deque<TCPReceiveBlock> blocks;

    std::size_t usedBytes = 0;
};