#pragma once

#include <cstdint>

// the Header is a detail of the data which i want to send or recive
// sequenceNumber is the number of this packet
// totalSendCount is how many times we will send it
// currentSendIndex is the times of this sending packet is
// payloadSize is the total buffer size of the data
struct PacketHeader
{
    std::uint32_t sequenceNumber = 0;
    std::uint8_t totalSendCount = 1;
    std::uint8_t currentSendIndex = 1;
    std::uint16_t payloadSize = 0;
};