#include <iostream>
#include <array>
#include <span>
#include <cassert>
#include <cstring>

#include "Network/Protocol/PacketProtocol.h"

int main()
{
    std::array<char, 1200> buffer{};

    const char firstData[] = {'A', 'B', 'C', 'D'};
    const char secondData[] = {'X', 'Y', 'Z'};

    const std::array<MessageView, 3> sourceMessages
    {{
        {100, firstData, sizeof(firstData)},
        {200, secondData, sizeof(secondData)},
        {300, nullptr, 0}
    }};

    std::size_t writtenSize = 0;

    assert(PacketProtocol::TryEncode(
        1000,
        3,
        1,
        sourceMessages,
        buffer.data(),
        buffer.size(),
        writtenSize));

    assert(writtenSize == 27);

    PacketHeader decodedHeader{};
    std::array<MessageView, 10> decodedMessages{};
    std::size_t messageCount = 0;

    // ================================
    // 1. Basic Decode Test
    // ================================

    assert(PacketProtocol::TryDecode(
        buffer.data(),
        writtenSize,
        decodedHeader,
        decodedMessages,
        messageCount));

    assert(messageCount == 3);

    std::cout << "Basic Decode Test Passed!\n";

    // ================================
    // 2. Packet Header Test
    // ================================

    assert(decodedHeader.sequenceNumber == 1000);
    assert(decodedHeader.totalSendCount == 3);
    assert(decodedHeader.currentSendIndex == 1);
    assert(decodedHeader.payloadSize == 19);

    std::cout << "Packet Header Test Passed!\n";

    // ================================
    // 3. Message Data Test
    // ================================

    assert(decodedMessages[0].messageId == 100);
    assert(decodedMessages[0].dataSize == 4);

    assert(std::memcmp(
        decodedMessages[0].data,
        firstData,
        sizeof(firstData)) == 0);

    assert(decodedMessages[1].messageId == 200);
    assert(decodedMessages[1].dataSize == 3);

    assert(std::memcmp(
        decodedMessages[1].data,
        secondData,
        sizeof(secondData)) == 0);

    std::cout << "Message Data Test Passed!\n";

    // ================================
    // 4. Empty Message Test
    // ================================

    assert(decodedMessages[2].messageId == 300);
    assert(decodedMessages[2].dataSize == 0);

    std::cout << "Empty Message Test Passed!\n";

    // ================================
    // 5. Zero-copy Test
    // ================================

    assert(decodedMessages[0].data == buffer.data() + 12);
    assert(decodedMessages[1].data == buffer.data() + 20);
    assert(decodedMessages[2].data == buffer.data() + 27);

    buffer[12] = 'Q';

    assert(decodedMessages[0].data[0] == 'Q');

    // Restore the original data.
    buffer[12] = 'A';

    std::cout << "Zero-copy Test Passed!\n";

    // ================================
    // 6. Null Buffer Test
    // ================================

    assert(!PacketProtocol::TryDecode(
        nullptr,
        writtenSize,
        decodedHeader,
        decodedMessages,
        messageCount));

    assert(messageCount == 0);

    std::cout << "Null Buffer Test Passed!\n";

    // ================================
    // 7. Incomplete Packet Test
    // ================================

    for (std::size_t receivedSize = 0;
         receivedSize < writtenSize;
         ++receivedSize)
    {
        assert(!PacketProtocol::TryDecode(
            buffer.data(),
            receivedSize,
            decodedHeader,
            decodedMessages,
            messageCount));

        assert(messageCount == 0);
    }

    std::cout << "Incomplete Packet Test Passed!\n";

    // ================================
    // 8. Invalid Packet Header Test
    // ================================

    auto invalidBuffer = buffer;

    // totalSendCount = 0
    invalidBuffer[4] = 0;

    assert(!PacketProtocol::TryDecode(
        invalidBuffer.data(),
        writtenSize,
        decodedHeader,
        decodedMessages,
        messageCount));

    assert(messageCount == 0);

    // currentSendIndex > totalSendCount
    invalidBuffer = buffer;
    invalidBuffer[5] = 4;

    assert(!PacketProtocol::TryDecode(
        invalidBuffer.data(),
        writtenSize,
        decodedHeader,
        decodedMessages,
        messageCount));

    assert(messageCount == 0);

    std::cout << "Invalid Packet Header Test Passed!\n";

    // ================================
    // 9. Invalid Payload Size Test
    // ================================

    invalidBuffer = buffer;

    // Change payloadSize from 19 to 20.
    invalidBuffer[7] = 20;

    assert(!PacketProtocol::TryDecode(
        invalidBuffer.data(),
        writtenSize,
        decodedHeader,
        decodedMessages,
        messageCount));

    assert(messageCount == 0);

    std::cout << "Invalid Payload Size Test Passed!\n";

    // ================================
    // 10. Invalid Message Size Test
    // ================================

    invalidBuffer = buffer;

    // Change the first messageSize to 65535.
    invalidBuffer[10] = static_cast<char>(0xFF);
    invalidBuffer[11] = static_cast<char>(0xFF);

    assert(!PacketProtocol::TryDecode(
        invalidBuffer.data(),
        writtenSize,
        decodedHeader,
        decodedMessages,
        messageCount));

    assert(messageCount == 0);

    std::cout << "Invalid Message Size Test Passed!\n";

    // ================================
    // 11. Insufficient Output Space Test
    // ================================

    std::array<MessageView, 2> smallOutput{};

    assert(!PacketProtocol::TryDecode(
        buffer.data(),
        writtenSize,
        decodedHeader,
        smallOutput,
        messageCount));

    assert(messageCount == 0);

    std::cout << "Insufficient Output Space Test Passed!\n";

    // ================================
    // 12. Empty Packet Test
    // ================================

    std::array<char, 8> emptyPacket{};
    std::size_t emptyPacketSize = 0;

    assert(PacketProtocol::TryEncode(
        2000,
        1,
        1,
        std::span<const MessageView>{},
        emptyPacket.data(),
        emptyPacket.size(),
        emptyPacketSize));

    assert(emptyPacketSize == 8);

    assert(PacketProtocol::TryDecode(
        emptyPacket.data(),
        emptyPacketSize,
        decodedHeader,
        std::span<MessageView>{},
        messageCount));

    assert(decodedHeader.sequenceNumber == 2000);
    assert(decodedHeader.payloadSize == 0);
    assert(messageCount == 0);

    std::cout << "Empty Packet Test Passed!\n";

    std::cout << "--------------------------------\n";
    std::cout << "All PacketProtocol Decode Tests Passed!\n";

    return 0;
}