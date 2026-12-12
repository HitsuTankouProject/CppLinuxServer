#pragma once

#include <cstdint>

struct MessageHeader
{
    // this is the massage specific number, like the ID number of each message
    // might link to a enum
    std::uint16_t messageId  = 0;
    // the size of the message have(MessageData's size)
    std::uint16_t messageSize = 0;
};