#include <iostream>
#include <array>
#include <cstdint>
#include <string>
#include <iomanip>

#include "Network/Packet/PacketWriter.h"
#include "Network/Packet/PacketReader.h"

int main()
{
    constexpr std::size_t bufferSize = 1200;
    constexpr std::size_t expectedSize = 54;

    std::array<char, bufferSize> buffer{};

    // ================================
    // PacketWriter
    // ================================

    PacketWriter writer(buffer.data(), buffer.size());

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
        std::cerr << "PacketWriter Failed!\n";
        return 1;
    }

    const std::size_t writtenSize = writer.GetWrittenSize();

    if (writtenSize != expectedSize)
    {
        std::cerr << "Written Size Test Failed!\n";
        return 1;
    }

    std::cout << "PacketWriter Test Passed!\n";
    std::cout << "Buffer Capacity: " << buffer.size() << '\n';
    std::cout << "Written Size: " << writtenSize << '\n';

    // Display the serialized bytes.
    std::cout << "\nSerialized Bytes:\n";

    for (std::size_t i = 0; i < writtenSize; i++)
    {
        std::cout << std::hex
                  << std::uppercase
                  << std::setw(2)
                  << std::setfill('0')
                  << static_cast<unsigned int>(
                         static_cast<std::uint8_t>(buffer[i]))
                  << ' ';
    }

    std::cout << std::dec << "\n\n";

    // ================================
    // PacketReader
    // ================================

    PacketReader reader(buffer.data(), writtenSize);

    std::uint8_t uint8Value = 0;
    std::string stringValue;
    std::uint64_t uint64Value = 0;
    bool boolValue = false;
    float floatValue = 0.0f;
    std::int32_t int32Value = 0;
    std::uint16_t uint16Value = 0;
    double doubleValue = 0.0;
    char charValue = '\0';
    std::int8_t int8Value = 0;
    std::uint32_t uint32Value = 0;
    std::int16_t int16Value = 0;
    std::int64_t int64Value = 0;

    if (!reader.TryReadUInt8(uint8Value) ||
        uint8Value != 1 ||
        reader.GetReadSize() != 1)
        return 1;

    std::cout << "UInt8 Round-trip Passed!\n";

    if (!reader.TryReadString(stringValue) ||
        stringValue != "Player" ||
        reader.GetReadSize() != 11)
        return 1;

    std::cout << "String Round-trip Passed!\n";

    if (!reader.TryReadUInt64(uint64Value) ||
        uint64Value != 1000 ||
        reader.GetReadSize() != 19)
        return 1;

    std::cout << "UInt64 Round-trip Passed!\n";

    if (!reader.TryReadBool(boolValue) ||
        boolValue != true ||
        reader.GetReadSize() != 20)
        return 1;

    std::cout << "Bool Round-trip Passed!\n";

    if (!reader.TryReadFloat(floatValue) ||
        floatValue != 1.5f ||
        reader.GetReadSize() != 24)
        return 1;

    std::cout << "Float Round-trip Passed!\n";

    if (!reader.TryReadInt32(int32Value) ||
        int32Value != -100 ||
        reader.GetReadSize() != 28)
        return 1;

    std::cout << "Int32 Round-trip Passed!\n";

    if (!reader.TryReadUInt16(uint16Value) ||
        uint16Value != 200 ||
        reader.GetReadSize() != 30)
        return 1;

    std::cout << "UInt16 Round-trip Passed!\n";

    if (!reader.TryReadDouble(doubleValue) ||
        doubleValue != -2.5 ||
        reader.GetReadSize() != 38)
        return 1;

    std::cout << "Double Round-trip Passed!\n";

    if (!reader.TryReadChar(charValue) ||
        charValue != 'A' ||
        reader.GetReadSize() != 39)
        return 1;

    std::cout << "Char Round-trip Passed!\n";

    if (!reader.TryReadInt8(int8Value) ||
        int8Value != -1 ||
        reader.GetReadSize() != 40)
        return 1;

    std::cout << "Int8 Round-trip Passed!\n";

    if (!reader.TryReadUInt32(uint32Value) ||
        uint32Value != 300 ||
        reader.GetReadSize() != 44)
        return 1;

    std::cout << "UInt32 Round-trip Passed!\n";

    if (!reader.TryReadInt16(int16Value) ||
        int16Value != -200 ||
        reader.GetReadSize() != 46)
        return 1;

    std::cout << "Int16 Round-trip Passed!\n";

    if (!reader.TryReadInt64(int64Value) ||
        int64Value != -1000 ||
        reader.GetReadSize() != 54)
        return 1;

    std::cout << "Int64 Round-trip Passed!\n";

    // ================================
    // Final Validation
    // ================================

    if (reader.GetReadSize() != writtenSize ||
        reader.GetRemainingSize() != 0)
        return 1;

    std::cout << "Final Offset Test Passed!\n";

    // Verify that unused buffer capacity cannot be read.
    if (reader.TryReadUInt8(uint8Value) ||
        uint8Value != 1 ||
        reader.GetReadSize() != writtenSize)
        return 1;

    std::cout << "Read Limit Test Passed!\n";

    // Verify that the reader can be reused.
    reader.Reset();

    if (reader.GetReadSize() != 0 ||
        reader.GetRemainingSize() != writtenSize ||
        !reader.TryReadUInt8(uint8Value) ||
        uint8Value != 1)
        return 1;

    std::cout << "Reader Reset Test Passed!\n";

    std::cout << "--------------------------------\n";
    std::cout << "All Packet Integration Tests Passed!\n";

    return 0;
}