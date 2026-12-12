#include <iostream>
#include <cstdint>

#include "Network/Serialization/ByteSerializer.h"

int main()
{
    char buffer[1]{};

    // Test writing both boolean values.
    for (bool originalValue : {false, true})
    {
        if (!ByteSerializer::TryWriteBool(
            originalValue, buffer, sizeof(buffer)))
        {
            std::cout << "Write Bool Failed!\n";
            return 1;
        }

        if (buffer[0] != static_cast<char>(originalValue))
        {
            std::cout << "Incorrect Byte Value!\n";
            return 1;
        }
    }

    std::cout << "All Bool Write Tests Passed!\n";

    // Test all 256 possible byte values.
    for (int byteValue = 0; byteValue <= 255; byteValue++)
    {
        buffer[0] = static_cast<char>(byteValue);

        bool decodedValue = false;
        bool expectedSuccess = byteValue <= 1;

        bool isSuccess = ByteSerializer::TryReadBool(
            buffer, sizeof(buffer), decodedValue);

        if (isSuccess != expectedSuccess)
        {
            std::cout << "Read Bool Failed: "
                      << byteValue << '\n';
            return 1;
        }

        if (isSuccess &&
            decodedValue != static_cast<bool>(byteValue))
        {
            std::cout << "Incorrect Bool Value!\n";
            return 1;
        }
    }

    std::cout << "All 256 Bool Read Tests Passed!\n";
    std::cout << "All Bool Tests Passed!\n";

    return 0;
}