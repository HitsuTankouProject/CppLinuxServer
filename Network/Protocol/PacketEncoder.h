#pragma once

#include <cstdint>
#include <cstddef>
#include <span>

#include "MessageView.h"
#include "PacketHeaderProtocol.h"
#include "MessageHeaderProtocol.h"

class PacketEncoder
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

private:
    // Calculate and validate the total payload size.
    static bool TryCalculatePayloadSize(std::span<const MessageView> messages, std::uint16_t& payloadSize);
};