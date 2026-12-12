#include <iostream>
#include <array>
#include <cassert>
#include <cstring>

#include "Network/Packet/PacketWriter.h"
#include "Network/Packet/PacketReader.h"

int main()
{
    const std::array<char, 12> buffer
    {
        'A', 'B', 'C', 'D',
        'E', 'F', 'G', 'H',
        'I', 'J', 'K', 'L'
    };

    PacketReader reader(buffer.data(), buffer.size());

    std::array<char, 4> targetData{};

    // ================================
    // 1. Basic Read Test
    // ================================

    assert(reader.TryReadBytes(
        targetData.data(), targetData.size()));

    assert(reader.GetReadSize() == 4);
    assert(reader.GetRemainingSize() == 8);

    assert(std::memcmp(
        targetData.data(), "ABCD", 4) == 0);

    std::cout << "Basic Read Test Passed!\n";

    // ================================
    // 2. Sequential Read Test
    // ================================

    assert(reader.TryReadBytes(
        targetData.data(), targetData.size()));

    assert(reader.GetReadSize() == 8);
    assert(reader.GetRemainingSize() == 4);

    assert(std::memcmp(
        targetData.data(), "EFGH", 4) == 0);

    std::cout << "Sequential Read Test Passed!\n";

    // ================================
    // 3. Insufficient Buffer Test
    // ================================

    std::array<char, 5> oversizedTarget
    {
        'X', 'X', 'X', 'X', 'X'
    };

    const auto previousTarget = oversizedTarget;

    assert(!reader.TryReadBytes(
        oversizedTarget.data(), oversizedTarget.size()));

    assert(reader.GetReadSize() == 8);
    assert(reader.GetRemainingSize() == 4);
    assert(oversizedTarget == previousTarget);

    std::cout << "Insufficient Buffer Test Passed!\n";

    // ================================
    // 4. Exact Capacity Test
    // ================================

    assert(reader.TryReadBytes(
        targetData.data(), targetData.size()));

    assert(reader.GetReadSize() == 12);
    assert(reader.GetRemainingSize() == 0);

    assert(std::memcmp(
        targetData.data(), "IJKL", 4) == 0);

    assert(!reader.TryReadBytes(targetData.data(), 1));

    std::cout << "Exact Capacity Test Passed!\n";

    // ================================
    // 5. Empty Data Test
    // ================================

    assert(reader.TryReadBytes(nullptr, 0));

    assert(reader.GetReadSize() == 12);
    assert(reader.GetRemainingSize() == 0);

    std::cout << "Empty Data Test Passed!\n";

    // ================================
    // 6. Null Destination Test
    // ================================

    reader.Reset();

    assert(!reader.TryReadBytes(nullptr, 4));

    assert(reader.GetReadSize() == 0);
    assert(reader.GetRemainingSize() == 12);

    std::cout << "Null Destination Test Passed!\n";

    // ================================
    // 7. Null Source Test
    // ================================

    PacketReader nullReader(nullptr, 12);

    const auto beforeNullRead = targetData;

    assert(!nullReader.TryReadBytes(
        targetData.data(), targetData.size()));

    assert(!nullReader.TryReadBytes(nullptr, 0));

    assert(nullReader.GetReadSize() == 0);
    assert(targetData == beforeNullRead);

    std::cout << "Null Source Test Passed!\n";

    // ================================
    // 8. Binary Data Test
    // ================================

    const std::array<char, 5> binaryData
    {
        static_cast<char>(0x00),
        static_cast<char>(0xFF),
        static_cast<char>(0x80),
        static_cast<char>(0x00),
        static_cast<char>(0xAB)
    };

    std::array<char, 5> binaryTarget{};

    PacketReader binaryReader(
        binaryData.data(), binaryData.size());

    assert(binaryReader.TryReadBytes(
        binaryTarget.data(), binaryTarget.size()));

    assert(binaryTarget == binaryData);
    assert(binaryReader.GetReadSize() == 5);
    assert(binaryReader.GetRemainingSize() == 0);

    std::cout << "Binary Data Test Passed!\n";

    // ================================
    // 9. Overlapping Memory Test
    // ================================

    std::array<char, 8> overlapBuffer
    {
        'A', 'B', 'C', 'D',
        'E', 'F', 'G', 'H'
    };

    PacketReader overlapReader(
        overlapBuffer.data(), overlapBuffer.size());

    assert(overlapReader.TryReadBytes(
        overlapBuffer.data() + 2, 6));

    assert(overlapReader.GetReadSize() == 6);
    assert(overlapReader.GetRemainingSize() == 2);

    assert(std::memcmp(
        overlapBuffer.data(), "ABABCDEF", 8) == 0);

    std::cout << "Overlapping Memory Test Passed!\n";

    // ================================
    // 10. Reset and Reuse Test
    // ================================

    reader.Reset();

    assert(reader.GetReadSize() == 0);
    assert(reader.GetRemainingSize() == 12);

    assert(reader.TryReadBytes(
        targetData.data(), targetData.size()));

    assert(std::memcmp(
        targetData.data(), "ABCD", 4) == 0);

    std::cout << "Reset and Reuse Test Passed!\n";

    // ================================
    // 11. Writer / Reader Integration Test
    // ================================

    std::array<char, 1200> packetBuffer{};

    PacketWriter writer(
        packetBuffer.data(), packetBuffer.size());

    const std::uint32_t originalId = 100;
    const float originalValue = 1.5f;
    const std::uint16_t originalNumber = 200;

    assert(writer.TryWriteUInt32(originalId));

    assert(writer.TryWriteBytes(
        binaryData.data(), binaryData.size()));

    assert(writer.TryWriteFloat(originalValue));
    assert(writer.TryWriteUInt16(originalNumber));

    const std::size_t writtenSize =
        writer.GetWrittenSize();

    assert(writtenSize == 15);

    PacketReader integrationReader(
        packetBuffer.data(), writtenSize);

    std::uint32_t decodedId = 0;
    std::array<char, 5> decodedData{};
    float decodedValue = 0.0f;
    std::uint16_t decodedNumber = 0;

    assert(integrationReader.TryReadUInt32(decodedId));
    assert(integrationReader.GetReadSize() == 4);

    assert(integrationReader.TryReadBytes(
        decodedData.data(), decodedData.size()));

    assert(integrationReader.GetReadSize() == 9);

    assert(integrationReader.TryReadFloat(decodedValue));
    assert(integrationReader.GetReadSize() == 13);

    assert(integrationReader.TryReadUInt16(decodedNumber));
    assert(integrationReader.GetReadSize() == 15);

    assert(decodedId == originalId);
    assert(decodedData == binaryData);
    assert(decodedValue == originalValue);
    assert(decodedNumber == originalNumber);

    assert(integrationReader.GetRemainingSize() == 0);

    assert(!integrationReader.TryReadBytes(
        decodedData.data(), 1));

    std::cout << "Writer / Reader Integration Test Passed!\n";

    std::cout << "--------------------------------\n";
    std::cout << "All TryReadBytes Tests Passed!\n";

    return 0;
}