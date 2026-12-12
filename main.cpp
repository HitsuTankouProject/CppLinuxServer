#include <iostream>
#include <cstdint>

#include "Network/Serialization/ByteSerializer.h"

int main()
{
    char buffer[sizeof(char)]{};

    for (int byteValue = 0; byteValue <= 255; byteValue++)
    {
        char originalValue = static_cast<char>(byteValue);
        char decodedValue = 0;

        // Serialize the character.
        if (!ByteSerializer::TryWriteChar(
            originalValue, buffer, sizeof(buffer)))
        {
            std::cout << "Write Char Failed!\n";
            return 1;
        }

        // Check the serialized byte value.
        if (static_cast<std::uint8_t>(buffer[0]) != byteValue)
        {
            std::cout << "Incorrect Byte Value!\n";
            return 1;
        }

        // Deserialize the character.
        if (!ByteSerializer::TryReadChar(
            buffer, sizeof(buffer), decodedValue))
        {
            std::cout << "Read Char Failed!\n";
            return 1;
        }

        // Compare the original and decoded values.
        if (originalValue != decodedValue)
        {
            std::cout << "Round-trip Test Failed!\n";
            return 1;
        }
    }

    std::cout << "All 256 Char Tests Passed!\n";

    return 0;
}