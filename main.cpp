#include <iostream>
#include <array>
#include <cstdint>
#include <limits>

#include "Network/Protocol/MessageHeader.h"
#include "Network/Protocol/MessageHeaderSerializer.h"

int main()
{
    constexpr std::size_t headerSize =
        MessageHeaderSerializer::HeaderSize;

    std::array<char, headerSize> buffer{};

    const MessageHeader originalHeader{100, 20};

    // ================================
    // Serialization Test
    // ================================

    PacketWriter writer(buffer.data(), buffer.size());

    if (!MessageHeaderSerializer::TryWrite(
            originalHeader, writer))
        return 1;

    if (writer.GetWrittenSize() != headerSize ||
        writer.GetRemainingSize() != 0)
        return 1;

    std::cout << "Serialization Test Passed!\n";

    // ================================
    // Serialized Bytes Test
    // ================================

    const std::array<std::uint8_t, headerSize> expectedBytes
    {
        0x00, 0x64,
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

    MessageHeader decodedHeader{};

    if (!MessageHeaderSerializer::TryRead(
            decodedHeader, reader))
        return 1;

    if (decodedHeader.messageId != originalHeader.messageId ||
        decodedHeader.messageSize != originalHeader.messageSize)
        return 1;

    if (reader.GetReadSize() != headerSize ||
        reader.GetRemainingSize() != 0)
        return 1;

    std::cout << "Deserialization Test Passed!\n";

    // ================================
    // Insufficient Write Buffer Test
    // ================================

    for (std::size_t i = 0; i < headerSize; i++)
    {
        std::array<char, headerSize> smallBuffer{};
        smallBuffer.fill(static_cast<char>(0xAA));

        const auto originalBuffer = smallBuffer;

        PacketWriter smallWriter(smallBuffer.data(), i);

        if (MessageHeaderSerializer::TryWrite(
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

        MessageHeader targetHeader{999, 50};

        if (MessageHeaderSerializer::TryRead(
                targetHeader, incompleteReader))
            return 1;

        if (incompleteReader.GetReadSize() != 0 ||
            incompleteReader.GetRemainingSize() != i ||
            targetHeader.messageId != 999 ||
            targetHeader.messageSize != 50)
            return 1;
    }

    std::cout << "Incomplete Header Test Passed!\n";

    // ================================
    // Null Buffer Test
    // ================================

    PacketWriter nullWriter(nullptr, headerSize);
    PacketReader nullReader(nullptr, headerSize);

    MessageHeader targetHeader{999, 50};

    if (MessageHeaderSerializer::TryWrite(
            originalHeader, nullWriter) ||
        MessageHeaderSerializer::TryRead(
            targetHeader, nullReader))
        return 1;

    if (nullWriter.GetWrittenSize() != 0 ||
        nullReader.GetReadSize() != 0 ||
        targetHeader.messageId != 999 ||
        targetHeader.messageSize != 50)
        return 1;

    std::cout << "Null Buffer Test Passed!\n";

    // ================================
    // Boundary Value Test
    // ================================

    constexpr std::uint16_t maxValue =
        std::numeric_limits<std::uint16_t>::max();

    const std::array<MessageHeader, 4> boundaryHeaders
    {{
        {0, 0},
        {0, maxValue},
        {maxValue, 0},
        {maxValue, maxValue}
    }};

    for (const MessageHeader& testHeader : boundaryHeaders)
    {
        writer.Reset();
        reader.Reset();

        if (!MessageHeaderSerializer::TryWrite(
                testHeader, writer))
            return 1;

        if (!MessageHeaderSerializer::TryRead(
                decodedHeader, reader))
            return 1;

        if (decodedHeader.messageId != testHeader.messageId ||
            decodedHeader.messageSize != testHeader.messageSize ||
            writer.GetWrittenSize() != headerSize ||
            reader.GetReadSize() != headerSize)
            return 1;
    }

    std::cout << "Boundary Value Test Passed!\n";

    // ================================
    // Multiple Message Headers Test
    // ================================

    std::array<char, headerSize * 3> multipleBuffer{};

    const std::array<MessageHeader, 3> messageHeaders
    {{
        {100, 20},
        {200, 10},
        {300, 30}
    }};

    PacketWriter multipleWriter(
        multipleBuffer.data(), multipleBuffer.size());

    for (const MessageHeader& messageHeader : messageHeaders)
    {
        if (!MessageHeaderSerializer::TryWrite(
                messageHeader, multipleWriter))
            return 1;
    }

    if (multipleWriter.GetWrittenSize() != headerSize * 3 ||
        multipleWriter.GetRemainingSize() != 0)
        return 1;

    PacketReader multipleReader(
        multipleBuffer.data(),
        multipleWriter.GetWrittenSize());

    for (const MessageHeader& messageHeader : messageHeaders)
    {
        if (!MessageHeaderSerializer::TryRead(
                decodedHeader, multipleReader))
            return 1;

        if (decodedHeader.messageId != messageHeader.messageId ||
            decodedHeader.messageSize != messageHeader.messageSize)
            return 1;
    }

    if (multipleReader.GetReadSize() != headerSize * 3 ||
        multipleReader.GetRemainingSize() != 0)
        return 1;

    std::cout << "Multiple Message Headers Test Passed!\n";

    std::cout << "--------------------------------\n";
    std::cout << "All MessageHeaderSerializer Tests Passed!\n";

    return 0;
}