#pragma once

#include <cstdint>
#include <cstddef>
#include "../Packet/PacketWriter.h"
#include "../Packet/PacketReader.h"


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

class PacketHeaderProtocol
{
public:
    static constexpr std::size_t HeaderSize = 8;

    static bool TryWrite(const PacketHeader& header, PacketWriter& writer);
    static bool TryRead(PacketHeader& header, PacketReader& reader);
    
    // checking the value in side the Header
    static bool IsValidHeader(const PacketHeader& header);
    // checking the data size of the packet Header told is right or not
    static bool IsValidPacketSize(const PacketHeader& header, std::size_t receivedSize);
};
