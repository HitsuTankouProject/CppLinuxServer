#include "PacketProtocol.h"
#include "../Packet/PacketWriter.h"
#include <limits>


bool PacketProtocol::TryCalculatePayloadSize(std::span<const MessageView> messages, std::uint16_t& payloadSize)
{
    constexpr std::size_t maxPayloadSize = std::numeric_limits<std::uint16_t>::max();

    constexpr std::size_t messageHeaderSize = MessageHeaderProtocol::HeaderSize;

    std::size_t totalPayloadSize = 0;

    for (const MessageView& message : messages)
    {
        // Check if the message data pointer is valid.
        if (message.dataSize > 0 && message.data == nullptr)
            return false;

        // Check if the message data size exceeds the limit.
        if (message.dataSize > maxPayloadSize)
            return false;

        // Calculate the total size of the current message.
        const std::size_t totalMessageSize = messageHeaderSize + message.dataSize;

        // Check if the total payload size exceeds the limit.
        if (totalMessageSize > maxPayloadSize - totalPayloadSize)
            return false;

        // Accumulate the message size.
        totalPayloadSize += totalMessageSize;
    }

    // Update the output after successful validation.
    payloadSize = static_cast<std::uint16_t>(totalPayloadSize);

    return true;
}

bool PacketProtocol::TryEncode(
    std::uint32_t sequenceNumber,
    std::uint8_t totalSendCount,
    std::uint8_t currentSendIndex,
    std::span<const MessageView> messages,
    char* buffer,
    std::size_t bufferSize,
    std::size_t& writtenSize)
{
    writtenSize = 0;

    // Check if the destination buffer is valid.
    if (buffer == nullptr) return false;

    // Calculate and validate the total payload size.
    std::uint16_t payloadSize = 0;

    if (!TryCalculatePayloadSize(messages, payloadSize))
        return false;

    // Create the packet header.
    const PacketHeader packetHeader
    {
        sequenceNumber,
        totalSendCount,
        currentSendIndex,
        payloadSize
    };

    // Validate the packet header.
    if (!PacketHeaderProtocol::IsValidHeader(packetHeader))
        return false;

    // Calculate the total packet size.
    const std::size_t totalPacketSize =
        PacketHeaderProtocol::HeaderSize + payloadSize;

    // Check if the destination buffer has enough space.
    if (totalPacketSize > bufferSize)
        return false;

    PacketWriter writer(buffer, bufferSize);

    // Serialize the packet header.
    if (!PacketHeaderProtocol::TryWrite(packetHeader, writer))
        return false;

    // Serialize all messages.
    for (const MessageView& message : messages)
    {
        // Create the message header.
        const MessageHeader messageHeader
        {
            message.messageId,
            static_cast<std::uint16_t>(message.dataSize)
        };

        // Serialize the message header.
        if (!MessageHeaderProtocol::TryWrite(messageHeader, writer))
            return false;

        // Copy the serialized message data.
        if (!writer.TryWriteBytes(message.data, message.dataSize))
            return false;
    }

    // Update the total written size.
    writtenSize = writer.GetWrittenSize();

    return true;
}