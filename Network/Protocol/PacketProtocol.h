#pragma once

#include <cstdint>
#include <cstddef>
#include <span>

#include "MessageView.h"
#include "PacketHeaderProtocol.h"
#include "MessageHeaderProtocol.h"

// The fomale of the Packet will be
// PacketHeader + (message + Data) * n
// I dont know should I need the totalSendCount or currentSendIndex
// if I want to send it completely. then use the TCP
// if I using this, the UDP sending will became heavy

class PacketProtocol
{
public:

    // Encode multiple messages into a single packet.
    static bool TryEncode(
        std::uint32_t sequenceNumber,
        std::uint8_t totalSendCount,
        std::uint8_t currentSendIndex,
        std::span<const MessageView> messages,
        char* buffer,
        std::size_t bufferSize,
        std::size_t& writtenSize);

    static bool TryDecode(
        const char* buffer,
        std::size_t receivedSize,
        PacketHeader& packetHeader,
        std::span<MessageView> messages,
        std::size_t& messageCount);

private:
    // Calculate and validate the total payload size.
    static bool TryCalculatePayloadSize(std::span<const MessageView> messages, std::uint16_t& payloadSize);
};