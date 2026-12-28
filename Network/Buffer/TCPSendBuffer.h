#pragma once

#include <cstddef>
#include <deque>
#include <vector>

// Store an individual TCP transmission buffer.
struct TCPSendData
{
    std::vector<char> data;
    std::size_t sentBytes = 0;
};

// Manage pending TCP data in FIFO order.
struct TCPSendBuffer
{
    std::deque<TCPSendData> pendingData;
    std::size_t pendingBytes = 0;
};
