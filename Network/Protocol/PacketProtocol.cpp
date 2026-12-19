#include "PacketProtocol.h"
#include "../Packet/PacketWriter.h"
#include "../Packet/PacketReader.h"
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

    if (!TryCalculatePayloadSize(messages, payloadSize)) return false;

    // Create the packet header.
    const PacketHeader packetHeader
    {
        sequenceNumber,
        totalSendCount,
        currentSendIndex,
        payloadSize
    };

    // Validate the packet header.
    if (!PacketHeaderProtocol::IsValidHeader(packetHeader)) return false;

    // Calculate the total packet size.
    const std::size_t totalPacketSize = PacketHeaderProtocol::HeaderSize + payloadSize;

    // Check if the destination buffer has enough space.
    if (totalPacketSize > bufferSize) return false;

    PacketWriter writer(buffer, bufferSize);

    // Serialize the packet header.
    if (!PacketHeaderProtocol::TryWrite(packetHeader, writer)) return false;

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

bool PacketProtocol::TryDecode(
    const char* buffer,
    std::size_t receivedSize,
    PacketHeader& packetHeader,
    std::span<MessageView> messages,
    std::size_t& messageCount)
{
    // Initialize the output message count.
    messageCount = 0;

    // Check if the source buffer is valid.
    if (buffer == nullptr) return false;

    // the receivedSize is we want 
    // PacketHeaderProtocol::HeaderSize is recived data's total size
    // to do the first check that recived data is we need
    if (receivedSize < PacketHeaderProtocol::HeaderSize) return false;

    // Create a reader for the received packet.
    // just a empty for store the recived data
    PacketReader reader(buffer, receivedSize);

    // Temporarily store the decoded packet header.
    PacketHeader decodedHeader{};

    // 1. TryRead = check the received packet, 
    // if success, the decodedHeader will updated with the decoded values.
    // 2. IsValidHeader = check the decoded values follow the protocol rules.
    // 3. IsValidPacketSize = check if the declared payload size matches
    if (!PacketHeaderProtocol::TryRead(decodedHeader, reader)
        || !PacketHeaderProtocol::IsValidHeader(decodedHeader)
        || !PacketHeaderProtocol::IsValidPacketSize(decodedHeader, receivedSize))
        return false;

    std::size_t decodedCount = 0;
    MessageHeader messageHeader{};
    // Decode messages until the entire payload has been consumed.
    while (reader.GetRemainingSize() > 0)
    {
        // Check if the output has enough space for another message.
        if (decodedCount >= messages.size()) return false;

        // Reset the used Message Header, didn't need to new one
        messageHeader.ResetMessageHeader();

        // Deserialize the message header.
        // Validate the message body size.
        if (!MessageHeaderProtocol::TryRead(messageHeader, reader)
            || !MessageHeaderProtocol::IsValidMessageSize(messageHeader, reader.GetRemainingSize()))
        return false;


        std::span<const char> messageData;

        // Create a view of the message body without copying.
        if (!reader.TryReadBytesView(messageData, messageHeader.messageSize)) return false;

        // Store the decoded message view.
        messages[decodedCount] = MessageView
        {
            messageHeader.messageId,
            messageData.data(),
            messageData.size()
        };

        // Advance to the next message.
        decodedCount++;
    }

    // Update the outputs after successful decoding.
    packetHeader = decodedHeader;
    messageCount = decodedCount;

    return true;
}