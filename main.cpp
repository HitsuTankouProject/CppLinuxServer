#include <iostream>
#include <array>
#include <vector>
#include <cassert>
#include <cstring>
#include <limits>

#include "Network/Protocol/PacketEncoder.h"
#include "Network/Packet/PacketReader.h"

int main()
{
    std::array<char, 1200> buffer{};
    std::size_t writtenSize = 0;

    const std::array<char, 4> firstData
    {
        'A', 'B', 'C', 'D'
    };

    const std::array<char, 3> secondData
    {
        'X', 'Y', 'Z'
    };

    const std::array<MessageView, 1> singleMessage
    {{
        {100, firstData.data(), firstData.size()}
    }};

    // ================================
    // 1. Single Message Test
    // ================================

    assert(PacketEncoder::TryEncode(
        100, 1, 1,
        singleMessage,
        buffer.data(), buffer.size(),
        writtenSize));

    assert(writtenSize == 16);

    const std::array<char, 16> expectedData
    {
        // PacketHeader
        0x00, 0x00, 0x00, 0x64,
        0x01, 0x01,
        0x00, 0x08,

        // MessageHeader
        0x00, 0x64,
        0x00, 0x04,

        // MessageData
        'A', 'B', 'C', 'D'
    };

    assert(std::memcmp(
        buffer.data(),
        expectedData.data(),
        expectedData.size()) == 0);

    std::cout << "Single Message Test Passed!\n";

    // ================================
    // 2. Multiple Messages Test
    // ================================

    const std::array<MessageView, 3> messages
    {{
        {100, firstData.data(), firstData.size()},
        {200, secondData.data(), secondData.size()},
        {300, nullptr, 0}
    }};

    assert(PacketEncoder::TryEncode(
        200, 3, 2,
        messages,
        buffer.data(), buffer.size(),
        writtenSize));

    assert(writtenSize == 27);

    PacketReader reader(buffer.data(), writtenSize);

    PacketHeader packetHeader{};

    assert(PacketHeaderProtocol::TryRead(
        packetHeader, reader));

    assert(packetHeader.sequenceNumber == 200);
    assert(packetHeader.totalSendCount == 3);
    assert(packetHeader.currentSendIndex == 2);
    assert(packetHeader.payloadSize == 19);

    assert(PacketHeaderProtocol::IsValidHeader(
        packetHeader));

    assert(PacketHeaderProtocol::IsValidPacketSize(
        packetHeader, writtenSize));

    for (const MessageView& originalMessage : messages)
    {
        MessageHeader messageHeader{};

        assert(MessageHeaderProtocol::TryRead(
            messageHeader, reader));

        assert(MessageHeaderProtocol::IsValidMessageSize(
            messageHeader, reader.GetRemainingSize()));

        assert(messageHeader.messageId ==
            originalMessage.messageId);

        assert(messageHeader.messageSize ==
            originalMessage.dataSize);

        std::vector<char> decodedData(
            messageHeader.messageSize);

        assert(reader.TryReadBytes(
            decodedData.data(), decodedData.size()));

        if (originalMessage.dataSize > 0)
        {
            assert(std::memcmp(
                decodedData.data(),
                originalMessage.data,
                originalMessage.dataSize) == 0);
        }
    }

    assert(reader.GetRemainingSize() == 0);
    assert(reader.GetReadSize() == writtenSize);

    std::cout << "Multiple Messages Test Passed!\n";

    // ================================
    // 3. Empty Packet Test
    // ================================

    assert(PacketEncoder::TryEncode(
        300, 1, 1,
        std::span<const MessageView>{},
        buffer.data(), buffer.size(),
        writtenSize));

    assert(writtenSize == 8);

    PacketReader emptyReader(
        buffer.data(), writtenSize);

    PacketHeader emptyHeader{};

    assert(PacketHeaderProtocol::TryRead(
        emptyHeader, emptyReader));

    assert(emptyHeader.payloadSize == 0);
    assert(emptyReader.GetRemainingSize() == 0);

    std::cout << "Empty Packet Test Passed!\n";

    // ================================
    // 4. Zero-size Message Test
    // ================================

    const std::array<MessageView, 1> emptyMessage
    {{
        {0, nullptr, 0}
    }};

    assert(PacketEncoder::TryEncode(
        400, 1, 1,
        emptyMessage,
        buffer.data(), buffer.size(),
        writtenSize));

    assert(writtenSize == 12);

    PacketReader zeroSizeReader(
        buffer.data(), writtenSize);

    PacketHeader zeroSizePacketHeader{};
    MessageHeader zeroSizeMessageHeader{};

    assert(PacketHeaderProtocol::TryRead(
        zeroSizePacketHeader, zeroSizeReader));

    assert(MessageHeaderProtocol::TryRead(
        zeroSizeMessageHeader, zeroSizeReader));

    assert(zeroSizePacketHeader.payloadSize == 4);
    assert(zeroSizeMessageHeader.messageId == 0);
    assert(zeroSizeMessageHeader.messageSize == 0);
    assert(zeroSizeReader.GetRemainingSize() == 0);

    std::cout << "Zero-size Message Test Passed!\n";

    // Prepare the buffer for failure tests.
    buffer.fill(static_cast<char>(0xAA));

    const auto originalBuffer = buffer;

    // ================================
    // 5. Invalid Packet Header Test
    // ================================

    writtenSize = 999;

    assert(!PacketEncoder::TryEncode(
        100, 0, 1,
        singleMessage,
        buffer.data(), buffer.size(),
        writtenSize));

    assert(writtenSize == 0);
    assert(buffer == originalBuffer);

    writtenSize = 999;

    assert(!PacketEncoder::TryEncode(
        100, 1, 0,
        singleMessage,
        buffer.data(), buffer.size(),
        writtenSize));

    assert(writtenSize == 0);
    assert(buffer == originalBuffer);

    writtenSize = 999;

    assert(!PacketEncoder::TryEncode(
        100, 2, 3,
        singleMessage,
        buffer.data(), buffer.size(),
        writtenSize));

    assert(writtenSize == 0);
    assert(buffer == originalBuffer);

    std::cout << "Invalid Packet Header Test Passed!\n";

    // ================================
    // 6. Invalid Message Pointer Test
    // ================================

    const std::array<MessageView, 2> invalidMessages
    {{
        {100, firstData.data(), firstData.size()},
        {200, nullptr, 10}
    }};

    writtenSize = 999;

    assert(!PacketEncoder::TryEncode(
        100, 1, 1,
        invalidMessages,
        buffer.data(), buffer.size(),
        writtenSize));

    assert(writtenSize == 0);
    assert(buffer == originalBuffer);

    std::cout << "Invalid Message Pointer Test Passed!\n";

    // ================================
    // 7. Insufficient Buffer Test
    // ================================

    for (std::size_t i = 0; i < 16; i++)
    {
        writtenSize = 999;

        assert(!PacketEncoder::TryEncode(
            100, 1, 1,
            singleMessage,
            buffer.data(), i,
            writtenSize));

        assert(writtenSize == 0);
        assert(buffer == originalBuffer);
    }

    std::cout << "Insufficient Buffer Test Passed!\n";

    // ================================
    // 8. Null Destination Test
    // ================================

    writtenSize = 999;

    assert(!PacketEncoder::TryEncode(
        100, 1, 1,
        singleMessage,
        nullptr, 1200,
        writtenSize));

    assert(writtenSize == 0);

    std::cout << "Null Destination Test Passed!\n";

    // ================================
    // 9. Exact Capacity Test
    // ================================

    assert(PacketEncoder::TryEncode(
        100, 1, 1,
        singleMessage,
        buffer.data(), 16,
        writtenSize));

    assert(writtenSize == 16);

    assert(std::memcmp(
        buffer.data(),
        expectedData.data(),
        expectedData.size()) == 0);

    // Check that bytes outside the packet remain unchanged.
    for (std::size_t i = 16; i < buffer.size(); i++)
    {
        assert(buffer[i] == static_cast<char>(0xAA));
    }

    std::cout << "Exact Capacity Test Passed!\n";

    // ================================
    // 10. Maximum Payload Size Test
    // ================================

    constexpr std::size_t maxPayloadSize =
        std::numeric_limits<std::uint16_t>::max();

    constexpr std::size_t maxMessageDataSize =
        maxPayloadSize - MessageHeaderProtocol::HeaderSize;

    constexpr std::size_t maxPacketSize =
        PacketHeaderProtocol::HeaderSize + maxPayloadSize;

    std::vector<char> largeData(
        maxMessageDataSize, 'A');

    std::vector<char> largeBuffer(maxPacketSize);

    const std::array<MessageView, 1> largeMessage
    {{
        {65535, largeData.data(), largeData.size()}
    }};

    assert(PacketEncoder::TryEncode(
        std::numeric_limits<std::uint32_t>::max(),
        255, 255,
        largeMessage,
        largeBuffer.data(), largeBuffer.size(),
        writtenSize));

    assert(writtenSize == maxPacketSize);

    PacketReader largeReader(
        largeBuffer.data(), writtenSize);

    PacketHeader largePacketHeader{};
    MessageHeader largeMessageHeader{};

    assert(PacketHeaderProtocol::TryRead(
        largePacketHeader, largeReader));

    assert(MessageHeaderProtocol::TryRead(
        largeMessageHeader, largeReader));

    assert(largePacketHeader.sequenceNumber ==
        std::numeric_limits<std::uint32_t>::max());

    assert(largePacketHeader.totalSendCount == 255);
    assert(largePacketHeader.currentSendIndex == 255);
    assert(largePacketHeader.payloadSize == maxPayloadSize);

    assert(largeMessageHeader.messageId == 65535);
    assert(largeMessageHeader.messageSize ==
        maxMessageDataSize);

    std::vector<char> decodedLargeData(
        maxMessageDataSize);

    assert(largeReader.TryReadBytes(
        decodedLargeData.data(),
        decodedLargeData.size()));

    assert(decodedLargeData == largeData);
    assert(largeReader.GetRemainingSize() == 0);

    std::cout << "Maximum Payload Size Test Passed!\n";

    // ================================
    // 11. Oversized Message Test
    // ================================

    std::vector<char> oversizedData(
        maxPayloadSize + 1, 'B');

    const std::array<MessageView, 1> oversizedMessage
    {{
        {100, oversizedData.data(), oversizedData.size()}
    }};

    const auto previousLargeBuffer = largeBuffer;

    writtenSize = 999;

    assert(!PacketEncoder::TryEncode(
        100, 1, 1,
        oversizedMessage,
        largeBuffer.data(), largeBuffer.size(),
        writtenSize));

    assert(writtenSize == 0);
    assert(largeBuffer == previousLargeBuffer);

    std::cout << "Oversized Message Test Passed!\n";

    // ================================
    // 12. Total Payload Overflow Test
    // ================================

    const std::array<MessageView, 2> overflowMessages
    {{
        {100, largeData.data(), largeData.size()},
        {200, nullptr, 0}
    }};

    writtenSize = 999;

    assert(!PacketEncoder::TryEncode(
        100, 1, 1,
        overflowMessages,
        largeBuffer.data(), largeBuffer.size(),
        writtenSize));

    assert(writtenSize == 0);
    assert(largeBuffer == previousLargeBuffer);

    std::cout << "Total Payload Overflow Test Passed!\n";

    std::cout << "--------------------------------\n";
    std::cout << "All PacketEncoder Tests Passed!\n";

    return 0;
}