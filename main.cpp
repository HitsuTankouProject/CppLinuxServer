#include <iostream>
#include <iomanip>
#include <limits>
#include <bit>
#include <cstdint>

#include "Network/Serialization/ByteSerializer.h"

bool TestFloat(float originalValue)
{
    char buffer[sizeof(float)]{};
    float decodedValue = 0.0f;

    // Serialize the float value.
    if (!ByteSerializer::TryWriteFloat(
        originalValue, buffer, sizeof(buffer)))
    {
        std::cout << "Serialization Failed!\n";
        return false;
    }

    // Deserialize the float value.
    if (!ByteSerializer::TryReadFloat(
        buffer, sizeof(buffer), decodedValue))
    {
        std::cout << "Deserialization Failed!\n";
        return false;
    }

    // Compare the original and decoded bit patterns.
    bool isSuccess =
        std::bit_cast<std::uint32_t>(originalValue) ==
        std::bit_cast<std::uint32_t>(decodedValue);

    std::cout << "Original Value: " << originalValue << '\n';

    std::cout << "Serialized Bytes: ";

    for (std::size_t i = 0; i < sizeof(buffer); i++)
    {
        std::cout << "0x"
                  << std::hex << std::uppercase
                  << std::setw(2) << std::setfill('0')
                  << static_cast<unsigned int>(
                      static_cast<std::uint8_t>(buffer[i]))
                  << ' ';
    }

    std::cout << std::dec << '\n';

    std::cout << "Decoded Value: " << decodedValue << '\n';

    std::cout << (isSuccess ? "Test Passed!" : "Test Failed!")
              << '\n';

    std::cout << "----------------------------------------\n";

    return isSuccess;
}

int main()
{
    const float testValues[] =
    {
        0.0f,
        -0.0f,
        1.0f,
        -1.0f,
        1.5f,
        -1.5f,
        0.1f,
        123.456f,
        -123.456f,
        std::numeric_limits<float>::max(),
        std::numeric_limits<float>::lowest(),
        std::numeric_limits<float>::min(),
        std::numeric_limits<float>::denorm_min(),
        std::numeric_limits<float>::infinity(),
        -std::numeric_limits<float>::infinity(),
        std::numeric_limits<float>::quiet_NaN()
    };

    for (float testValue : testValues)
    {
        if (!TestFloat(testValue))
            return 1;
    }

    std::cout << "All Float Tests Passed!\n";

    return 0;
}