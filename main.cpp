#include <iostream>
#include <cstdint>
#include <limits>

#include "Network/Protocol/PacketHeader.h"
#include "Network/Protocol/PacketHeaderSerializer.h"
#include "Network/Protocol/PacketHeaderValidator.h"

int main()
{
    constexpr std::size_t headerSize =
        PacketHeaderSerializer::HeaderSize;

    // ================================
    // Valid Header Test
    // ================================

    PacketHeader header{100, 3, 1, 20};

    if (!PacketHeaderValidator::IsValidHeader(header))
        return 1;

    std::cout << "Valid Header Test Passed!\n";

    // ================================
    // Zero Total Send Count Test
    // ================================

    header = {100, 0, 1, 20};

    if (PacketHeaderValidator::IsValidHeader(header))
        return 1;

    std::cout << "Zero Total Send Count Test Passed!\n";

    // ================================
    // Zero Send Index Test
    // ================================

    header = {100, 3, 0, 20};

    if (PacketHeaderValidator::IsValidHeader(header))
        return 1;

    std::cout << "Zero Send Index Test Passed!\n";

    // ================================
    // Invalid Send Index Test
    // ================================

    header = {100, 3, 4, 20};

    if (PacketHeaderValidator::IsValidHeader(header))
        return 1;

    std::cout << "Invalid Send Index Test Passed!\n";

    // ================================
    // All Send Count / Index Combinations
    // ================================

    for (int totalCount = 0; totalCount <= 255; totalCount++)
    {
        for (int sendIndex = 0; sendIndex <= 255; sendIndex++)
        {
            header.totalSendCount =
                static_cast<std::uint8_t>(totalCount);

            header.currentSendIndex =
                static_cast<std::uint8_t>(sendIndex);

            const bool expectedResult =
                totalCount > 0 &&
                sendIndex > 0 &&
                sendIndex <= totalCount;

            if (PacketHeaderValidator::IsValidHeader(header)
                != expectedResult)
                return 1;
        }
    }

    std::cout << "All 65536 Header Combinations Passed!\n";

    // ================================
    // Valid Packet Size Test
    // ================================

    header = {100, 3, 1, 20};

    if (!PacketHeaderValidator::IsValidPacketSize(
            header, headerSize + 20))
        return 1;

    std::cout << "Valid Packet Size Test Passed!\n";

    // ================================
    // Incomplete Header Test
    // ================================

    for (std::size_t i = 0; i < headerSize; i++)
    {
        if (PacketHeaderValidator::IsValidPacketSize(header, i))
            return 1;
    }

    std::cout << "Incomplete Header Test Passed!\n";

    // ================================
    // Incomplete Payload Test
    // ================================

    for (std::size_t i = 0; i < header.payloadSize; i++)
    {
        if (PacketHeaderValidator::IsValidPacketSize(
                header, headerSize + i))
            return 1;
    }

    std::cout << "Incomplete Payload Test Passed!\n";

    // ================================
    // Extra Payload Test
    // ================================

    if (PacketHeaderValidator::IsValidPacketSize(
            header, headerSize + 21))
        return 1;

    std::cout << "Extra Payload Test Passed!\n";

    // ================================
    // Empty Payload Test
    // ================================

    header = {0, 1, 1, 0};

    if (!PacketHeaderValidator::IsValidHeader(header) ||
        !PacketHeaderValidator::IsValidPacketSize(
            header, headerSize))
        return 1;

    if (PacketHeaderValidator::IsValidPacketSize(
            header, headerSize + 1))
        return 1;

    std::cout << "Empty Payload Test Passed!\n";

    // ================================
    // Maximum Payload Size Test
    // ================================

    constexpr std::uint16_t maxPayloadSize =
        std::numeric_limits<std::uint16_t>::max();

    header = {100, 1, 1, maxPayloadSize};

    if (!PacketHeaderValidator::IsValidPacketSize(
            header, headerSize + maxPayloadSize))
        return 1;

    if (PacketHeaderValidator::IsValidPacketSize(
            header, headerSize + maxPayloadSize + 1))
        return 1;

    std::cout << "Maximum Payload Size Test Passed!\n";

    // ================================
    // Maximum Received Size Test
    // ================================

    if (PacketHeaderValidator::IsValidPacketSize(
            header, std::numeric_limits<std::size_t>::max()))
        return 1;

    std::cout << "Maximum Received Size Test Passed!\n";

    std::cout << "--------------------------------\n";
    std::cout << "All PacketHeaderValidator Tests Passed!\n";

    return 0;
}