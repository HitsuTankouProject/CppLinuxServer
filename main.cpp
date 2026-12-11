#include "Network/Serialization/ByteSerializer.h"

#include <iostream>
#include <array>

int main()
{
    for (int testValue = 0; testValue <= 255; ++testValue)
    {
        std::uint8_t originalValue = static_cast<std::uint8_t>(testValue);
        std::uint8_t decodedValue = 0;

        std::array<char, sizeof(std::uint8_t)> buffer{};

        // Serialize the original value.
        if (!ByteSerializer::TryWriteUInt8(
            originalValue,
            buffer.data(),
            buffer.size()))
        {
            std::cerr << "Serialization Failed\n";
            return 1;
        }

        // Check the serialized byte.
        if (static_cast<std::uint8_t>(buffer[0]) != originalValue)
        {
            std::cerr << "Serialized Byte Check Failed\n";
            return 1;
        }

        // Deserialize the byte.
        if (!ByteSerializer::TryReadUInt8(
            buffer.data(),
            buffer.size(),
            decodedValue))
        {
            std::cerr << "Deserialization Failed\n";
            return 1;
        }

        // Compare the original and decoded values.
        if (originalValue != decodedValue)
        {
            std::cerr << "Round-trip Test Failed: "
                      << testValue << '\n';
            return 1;
        }

        std::cout << "Original: " << testValue
                  << " | Decoded: " << static_cast<int>(decodedValue)
                  << " | PASS\n";
    }

    std::cout << "All 256 UInt8 Tests Passed\n";

    return 0;
}