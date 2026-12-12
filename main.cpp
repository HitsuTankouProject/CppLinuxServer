#include <iostream>
#include <array>
#include <cstdint>

#include "Network/Protocol/PacketHeader.h"
#include "Network/Protocol/PacketHeaderSerializer.h"

int main()
{
    constexpr std::size_t headerSize =
        PacketHeaderSerializer::HeaderSize;

    std::array<char, headerSize> buffer{};

    const PacketHeader originalHeader
    {
        100, 3, 1, 20
    };

    // ================================
    // Serialization Test
    // ================================

    PacketWriter writer(buffer.data(), buffer.size());

    if (!PacketHeaderSerializer::TryWrite(
            originalHeader, writer))
        return 1;

    if (writer.GetWrittenSize() != headerSize ||
        writer.GetRemainingSize() != 0)
        return 1;

    std::cout << "Header Serialization Test Passed!\n";

    // Verify the serialized byte sequence.
    const std::array<std::uint8_t, headerSize> expectedBytes
    {
        0x00, 0x00, 0x00, 0x64,
        0x03,
        0x01,
        0x00, 0x14
    };

    for (std::size_t i = 0; i < headerSize; i++)
    {
        if (static_cast<std::uint8_t>(buffer[i]) !=
            expectedBytes[i])
            return 1;
    }

    std::cout << "Serialized Bytes Test Passed!\n";

    // ================================
    // Deserialization Test
    // ================================

    PacketReader reader(
        buffer.data(), writer.GetWrittenSize());

    PacketHeader decodedHeader{};

    if (!PacketHeaderSerializer::TryRead(
            decodedHeader, reader))
        return 1;

    if (decodedHeader.sequenceNumber !=
            originalHeader.sequenceNumber ||
        decodedHeader.totalSendCount !=
            originalHeader.totalSendCount ||
        decodedHeader.currentSendIndex !=
            originalHeader.currentSendIndex ||
        decodedHeader.payloadSize !=
            originalHeader.payloadSize)
        return 1;

    std::cout << "Header Deserialization Test Passed!\n";

    if (reader.GetReadSize() != headerSize ||
        reader.GetRemainingSize() != 0)
        return 1;

    std::cout << "Final Offset Test Passed!\n";

    // ================================
    // Insufficient Buffer Test
    // ================================

    for (std::size_t i = 0; i < headerSize; i++)
    {
        std::array<char, headerSize> smallBuffer{};
        smallBuffer.fill(static_cast<char>(0xAA));

        const auto originalBuffer = smallBuffer;

        PacketWriter smallWriter(smallBuffer.data(), i);

        if (PacketHeaderSerializer::TryWrite(
                originalHeader, smallWriter))
            return 1;

        if (smallWriter.GetWrittenSize() != 0 ||
            smallWriter.GetRemainingSize() != i ||
            smallBuffer != originalBuffer)
            return 1;
    }

    std::cout << "Insufficient Write Buffer Test Passed!\n";

    // ================================
    // Incomplete Header Test
    // ================================

    for (std::size_t i = 0; i < headerSize; i++)
    {
        PacketReader incompleteReader(buffer.data(), i);

        PacketHeader targetHeader
        {
            999, 5, 2, 50
        };

        if (PacketHeaderSerializer::TryRead(
                targetHeader, incompleteReader))
            return 1;

        if (incompleteReader.GetReadSize() != 0 ||
            incompleteReader.GetRemainingSize() != i ||
            targetHeader.sequenceNumber != 999 ||
            targetHeader.totalSendCount != 5 ||
            targetHeader.currentSendIndex != 2 ||
            targetHeader.payloadSize != 50)
            return 1;
    }

    std::cout << "Incomplete Header Test Passed!\n";

    // ================================
    // Null Buffer Test
    // ================================

    PacketWriter nullWriter(nullptr, headerSize);
    PacketReader nullReader(nullptr, headerSize);

    PacketHeader targetHeader
    {
        999, 5, 2, 50
    };

    if (PacketHeaderSerializer::TryWrite(
            originalHeader, nullWriter) ||
        PacketHeaderSerializer::TryRead(
            targetHeader, nullReader))
        return 1;

    if (nullWriter.GetWrittenSize() != 0 ||
        nullReader.GetReadSize() != 0 ||
        targetHeader.sequenceNumber != 999 ||
        targetHeader.totalSendCount != 5 ||
        targetHeader.currentSendIndex != 2 ||
        targetHeader.payloadSize != 50)
        return 1;

    std::cout << "Null Buffer Test Passed!\n";

    // ================================
    // Non-zero Offset Test
    // ================================

    std::array<char, headerSize + 2> offsetBuffer{};

    PacketWriter offsetWriter(
        offsetBuffer.data(), offsetBuffer.size());

    if (!offsetWriter.TryWriteUInt16(0x1234) ||
        !PacketHeaderSerializer::TryWrite(
            originalHeader, offsetWriter))
        return 1;

    if (offsetWriter.GetWrittenSize() != headerSize + 2)
        return 1;

    PacketReader offsetReader(
        offsetBuffer.data(), offsetWriter.GetWrittenSize());

    std::uint16_t prefixValue = 0;

    if (!offsetReader.TryReadUInt16(prefixValue) ||
        prefixValue != 0x1234 ||
        !PacketHeaderSerializer::TryRead(
            targetHeader, offsetReader))
        return 1;

    if (offsetReader.GetReadSize() != headerSize + 2 ||
        offsetReader.GetRemainingSize() != 0 ||
        targetHeader.sequenceNumber != 100 ||
        targetHeader.totalSendCount != 3 ||
        targetHeader.currentSendIndex != 1 ||
        targetHeader.payloadSize != 20)
        return 1;

    std::cout << "Non-zero Offset Test Passed!\n";

    std::cout << "--------------------------------\n";
    std::cout << "All PacketHeaderSerializer Tests Passed!\n";

    return 0;
}