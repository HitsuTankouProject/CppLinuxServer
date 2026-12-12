#include <iostream>
#include <array>
#include <cstdint>
#include <limits>

#include "Network/Protocol/PacketHeaderProtocol.h"
#include "Network/Protocol/MessageHeaderProtocol.h"

int main()
{
    constexpr std::size_t packetHeaderSize =
        PacketHeaderProtocol::HeaderSize;

    constexpr std::size_t messageHeaderSize =
        MessageHeaderProtocol::HeaderSize;

    // ================================
    // Packet Header Protocol Test
    // ================================

    std::array<char, packetHeaderSize> packetBuffer{};

    const PacketHeader originalPacketHeader{100, 3, 1, 24};

    PacketWriter packetWriter(
        packetBuffer.data(), packetBuffer.size());

    if (!PacketHeaderProtocol::TryWrite(
            originalPacketHeader, packetWriter))
        return 1;

    if (packetWriter.GetWrittenSize() != packetHeaderSize)
        return 1;

    const std::array<std::uint8_t, packetHeaderSize>
        expectedPacketBytes
    {
        0x00, 0x00, 0x00, 0x64,
        0x03, 0x01,
        0x00, 0x18
    };

    for (std::size_t i = 0; i < packetHeaderSize; i++)
    {
        if (static_cast<std::uint8_t>(packetBuffer[i]) !=
            expectedPacketBytes[i])
            return 1;
    }

    PacketReader packetReader(
        packetBuffer.data(), packetWriter.GetWrittenSize());

    PacketHeader decodedPacketHeader{};

    if (!PacketHeaderProtocol::TryRead(
            decodedPacketHeader, packetReader))
        return 1;

    if (decodedPacketHeader.sequenceNumber != 100 ||
        decodedPacketHeader.totalSendCount != 3 ||
        decodedPacketHeader.currentSendIndex != 1 ||
        decodedPacketHeader.payloadSize != 24 ||
        packetReader.GetRemainingSize() != 0)
        return 1;

    std::cout << "Packet Header Serialization Test Passed!\n";

    // ================================
    // Packet Header Validation Test
    // ================================

    PacketHeader validationHeader{100, 1, 1, 24};

    for (int totalCount = 0; totalCount <= 255; totalCount++)
    {
        for (int sendIndex = 0; sendIndex <= 255; sendIndex++)
        {
            validationHeader.totalSendCount =
                static_cast<std::uint8_t>(totalCount);

            validationHeader.currentSendIndex =
                static_cast<std::uint8_t>(sendIndex);

            const bool expectedResult =
                totalCount > 0 &&
                sendIndex > 0 &&
                sendIndex <= totalCount;

            if (PacketHeaderProtocol::IsValidHeader(
                    validationHeader) != expectedResult)
                return 1;
        }
    }

    std::cout << "Packet Header Validation Test Passed!\n";

    // ================================
    // Packet Size Validation Test
    // ================================

    for (std::size_t receivedSize = 0;
         receivedSize <= 64;
         receivedSize++)
    {
        const bool expectedResult =
            receivedSize == packetHeaderSize + 24;

        if (PacketHeaderProtocol::IsValidPacketSize(
                originalPacketHeader, receivedSize)
            != expectedResult)
            return 1;
    }

    if (PacketHeaderProtocol::IsValidPacketSize(
            originalPacketHeader,
            std::numeric_limits<std::size_t>::max()))
        return 1;

    std::cout << "Packet Size Validation Test Passed!\n";

    // ================================
    // Message Header Protocol Test
    // ================================

    std::array<char, messageHeaderSize> messageBuffer{};

    const MessageHeader originalMessageHeader{200, 20};

    PacketWriter messageWriter(
        messageBuffer.data(), messageBuffer.size());

    if (!MessageHeaderProtocol::TryWrite(
            originalMessageHeader, messageWriter))
        return 1;

    if (messageWriter.GetWrittenSize() != messageHeaderSize)
        return 1;

    const std::array<std::uint8_t, messageHeaderSize>
        expectedMessageBytes
    {
        0x00, 0xC8,
        0x00, 0x14
    };

    for (std::size_t i = 0; i < messageHeaderSize; i++)
    {
        if (static_cast<std::uint8_t>(messageBuffer[i]) !=
            expectedMessageBytes[i])
            return 1;
    }

    PacketReader messageReader(
        messageBuffer.data(),
        messageWriter.GetWrittenSize());

    MessageHeader decodedMessageHeader{};

    if (!MessageHeaderProtocol::TryRead(
            decodedMessageHeader, messageReader))
        return 1;

    if (decodedMessageHeader.messageId != 200 ||
        decodedMessageHeader.messageSize != 20 ||
        messageReader.GetRemainingSize() != 0)
        return 1;

    std::cout << "Message Header Serialization Test Passed!\n";

    // ================================
    // Message Size Validation Test
    // ================================

    for (std::size_t remainingSize = 0;
         remainingSize <= 40;
         remainingSize++)
    {
        const bool expectedResult = remainingSize >= 20;

        if (MessageHeaderProtocol::IsValidMessageSize(
                originalMessageHeader, remainingSize)
            != expectedResult)
            return 1;
    }

    const MessageHeader emptyMessageHeader{0, 0};

    if (!MessageHeaderProtocol::IsValidMessageSize(
            emptyMessageHeader, 0))
        return 1;

    const MessageHeader maxMessageHeader{65535, 65535};

    if (!MessageHeaderProtocol::IsValidMessageSize(
            maxMessageHeader, 65535) ||
        MessageHeaderProtocol::IsValidMessageSize(
            maxMessageHeader, 65534))
        return 1;

    std::cout << "Message Size Validation Test Passed!\n";

    // ================================
    // Insufficient Buffer Test
    // ================================

    for (std::size_t i = 0; i < packetHeaderSize; i++)
    {
        PacketWriter smallWriter(packetBuffer.data(), i);
        PacketReader smallReader(packetBuffer.data(), i);

        PacketHeader targetHeader{999, 5, 2, 50};

        const auto originalBuffer = packetBuffer;

        if (PacketHeaderProtocol::TryWrite(
                originalPacketHeader, smallWriter) ||
            PacketHeaderProtocol::TryRead(
                targetHeader, smallReader))
            return 1;

        if (smallWriter.GetWrittenSize() != 0 ||
            smallReader.GetReadSize() != 0 ||
            packetBuffer != originalBuffer ||
            targetHeader.sequenceNumber != 999 ||
            targetHeader.totalSendCount != 5 ||
            targetHeader.currentSendIndex != 2 ||
            targetHeader.payloadSize != 50)
            return 1;
    }

    for (std::size_t i = 0; i < messageHeaderSize; i++)
    {
        PacketWriter smallWriter(messageBuffer.data(), i);
        PacketReader smallReader(messageBuffer.data(), i);

        MessageHeader targetHeader{999, 50};

        const auto originalBuffer = messageBuffer;

        if (MessageHeaderProtocol::TryWrite(
                originalMessageHeader, smallWriter) ||
            MessageHeaderProtocol::TryRead(
                targetHeader, smallReader))
            return 1;

        if (smallWriter.GetWrittenSize() != 0 ||
            smallReader.GetReadSize() != 0 ||
            messageBuffer != originalBuffer ||
            targetHeader.messageId != 999 ||
            targetHeader.messageSize != 50)
            return 1;
    }

    std::cout << "Insufficient Buffer Test Passed!\n";

    // ================================
    // Null Buffer Test
    // ================================

    PacketWriter nullWriter(nullptr, 32);
    PacketReader nullReader(nullptr, 32);

    if (PacketHeaderProtocol::TryWrite(
            originalPacketHeader, nullWriter) ||
        PacketHeaderProtocol::TryRead(
            decodedPacketHeader, nullReader) ||
        MessageHeaderProtocol::TryWrite(
            originalMessageHeader, nullWriter) ||
        MessageHeaderProtocol::TryRead(
            decodedMessageHeader, nullReader))
        return 1;

    if (nullWriter.GetWrittenSize() != 0 ||
        nullReader.GetReadSize() != 0)
        return 1;

    std::cout << "Null Buffer Test Passed!\n";

    // ================================
    // Complete Packet Integration Test
    // ================================

    std::array<char, 1200> completeBuffer{};

    PacketWriter writer(
        completeBuffer.data(), completeBuffer.size());

    // Write the packet header.
    if (!PacketHeaderProtocol::TryWrite(
            originalPacketHeader, writer))
        return 1;

    // Write the message header.
    if (!MessageHeaderProtocol::TryWrite(
            originalMessageHeader, writer))
        return 1;

    // Write 20 bytes of message data.
    if (!writer.TryWriteUInt64(1000) ||
        !writer.TryWriteFloat(1.5f) ||
        !writer.TryWriteFloat(2.5f) ||
        !writer.TryWriteFloat(3.5f))
        return 1;

    const std::size_t writtenSize = writer.GetWrittenSize();

    if (writtenSize != 32)
        return 1;

    // Read the complete packet.
    PacketReader reader(
        completeBuffer.data(), writtenSize);

    PacketHeader packetHeader{};

    if (!PacketHeaderProtocol::TryRead(
            packetHeader, reader) ||
        !PacketHeaderProtocol::IsValidHeader(
            packetHeader) ||
        !PacketHeaderProtocol::IsValidPacketSize(
            packetHeader, writtenSize))
        return 1;

    MessageHeader messageHeader{};

    if (!MessageHeaderProtocol::TryRead(
            messageHeader, reader) ||
        !MessageHeaderProtocol::IsValidMessageSize(
            messageHeader, reader.GetRemainingSize()))
        return 1;

    if (messageHeader.messageId != 200 ||
        messageHeader.messageSize != 20)
        return 1;

    std::uint64_t testId = 0;
    float firstValue = 0.0f;
    float secondValue = 0.0f;
    float thirdValue = 0.0f;

    if (!reader.TryReadUInt64(testId) ||
        !reader.TryReadFloat(firstValue) ||
        !reader.TryReadFloat(secondValue) ||
        !reader.TryReadFloat(thirdValue))
        return 1;

    if (testId != 1000 ||
        firstValue != 1.5f ||
        secondValue != 2.5f ||
        thirdValue != 3.5f)
        return 1;

    if (reader.GetReadSize() != writtenSize ||
        reader.GetRemainingSize() != 0)
        return 1;

    std::cout << "Complete Packet Integration Test Passed!\n";

    std::cout << "--------------------------------\n";
    std::cout << "All Combined Protocol Tests Passed!\n";

    return 0;
}