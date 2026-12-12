#include <iostream>
#include <array>
#include <cstdint>
#include <iomanip>

#include "Network/Packet/PacketWriter.h"

int main()
{
    constexpr std::size_t bufferSize = 54;
    std::array<char, bufferSize> buffer{};

    PacketWriter writer(buffer.data(), buffer.size());

    // Serialize all supported data types.
    if (!writer.TryWriteUInt8(1) ||
        !writer.TryWriteString("Player") ||
        !writer.TryWriteUInt64(1000) ||
        !writer.TryWriteBool(true) ||
        !writer.TryWriteFloat(1.5f) ||
        !writer.TryWriteInt32(-100) ||
        !writer.TryWriteUInt16(200) ||
        !writer.TryWriteDouble(-2.5) ||
        !writer.TryWriteChar('A') ||
        !writer.TryWriteInt8(-1) ||
        !writer.TryWriteUInt32(300) ||
        !writer.TryWriteInt16(-200) ||
        !writer.TryWriteInt64(-1000))
    {
        std::cout << "Serialization Failed!\n";
        return 1;
    }

    std::cout << "All Data Types Written Successfully!\n";

    // Verify the final offset.
    if (writer.GetWrittenSize() != bufferSize ||
        writer.GetRemainingSize() != 0)
    {
        std::cout << "Offset Test Failed!\n";
        return 1;
    }

    std::cout << "Final Offset Test Passed!\n";

    // Expected big-endian byte sequence.
    const std::array<std::uint8_t, bufferSize> expectedBytes
    {
        0x01,                         // UInt8

        0x00, 0x00, 0x00, 0x06,       // String length
        0x50, 0x6C, 0x61,
        0x79, 0x65, 0x72,             // Player

        0x00, 0x00, 0x00, 0x00,       // UInt64
        0x00, 0x00, 0x03, 0xE8,

        0x01,                         // Bool

        0x3F, 0xC0, 0x00, 0x00,       // Float

        0xFF, 0xFF, 0xFF, 0x9C,       // Int32

        0x00, 0xC8,                   // UInt16

        0xC0, 0x04, 0x00, 0x00,       // Double
        0x00, 0x00, 0x00, 0x00,

        0x41,                         // Char

        0xFF,                         // Int8

        0x00, 0x00, 0x01, 0x2C,       // UInt32

        0xFF, 0x38,                   // Int16

        0xFF, 0xFF, 0xFF, 0xFF,       // Int64
        0xFF, 0xFF, 0xFC, 0x18
    };

    // Verify every serialized byte.
    for (std::size_t i = 0; i < bufferSize; i++)
    {
        if (static_cast<std::uint8_t>(buffer[i])
            != expectedBytes[i])
        {
            std::cout << "Byte mismatch at index: "
                      << i << '\n';
            return 1;
        }
    }

    std::cout << "Byte Sequence Test Passed!\n";

    // Verify that a failed write changes nothing.
    const auto originalBuffer = buffer;

    if (writer.TryWriteUInt8(255) ||
        writer.GetWrittenSize() != bufferSize ||
        buffer != originalBuffer)
        return 1;

    std::cout << "Buffer Full Test Passed!\n";

    // Reset and reuse the writer.
    writer.Reset();

    if (writer.GetWrittenSize() != 0 ||
        writer.GetRemainingSize() != bufferSize ||
        buffer != originalBuffer)
        return 1;

    if (!writer.TryWriteUInt32(100) ||
        writer.GetWrittenSize() != 4)
        return 1;

    std::cout << "Writer Reuse Test Passed!\n";

    std::cout << "--------------------------------\n";
    std::cout << "All PacketWriter Integration Tests Passed!\n";

    return 0;
}