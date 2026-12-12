#pragma once

#include <cstdint>
#include <cstddef>

// this struct just only use on local
// wont send to clients
// for tracking the data which we want and the copy sizes
struct MessageView
{
    // Identifies the message type.
    std::uint16_t messageId = 0;

    // Points to the serialized message data.
    const char* data = nullptr;

    // The size of the message data in bytes.
    std::size_t dataSize = 0;
};