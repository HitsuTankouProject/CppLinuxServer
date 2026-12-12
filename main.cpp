#include <iostream>
#include <iomanip>
#include <limits>
#include <bit>
#include <cstdint>

#include "Network/Serialization/ByteSerializer.h"

bool TestDouble(double originalValue)
{
    char buffer[sizeof(double)]{};
    double decodedValue = 0.0;

    // Serialize the double value.
    if (!ByteSerializer::TryWriteDouble(
        originalValue, buffer, sizeof(buffer)))
    {
        std::cout << "Serialization Failed!\n";
        return false;
    }

    // Deserialize the double value.
    if (!ByteSerializer::TryReadDouble(
        buffer, sizeof(buffer), decodedValue))
    {
        std::cout << "Deserialization Failed!\n";
        return false;
    }

    // Compare the original and decoded bit patterns.
    bool isSuccess =
        std::bit_cast<std::uint64_t>(originalValue) ==
        std::bit_cast<std::uint64_t>(decodedValue);

    std::cout << std::setprecision(17);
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
    const double testValues[] =
    {
        0.0,
        -0.0,
        1.0,
        -1.0,
        1.5,
        -1.5,
        0.1,
        123.456789012345,
        -123.456789012345,
        std::numeric_limits<double>::max(),
        std::numeric_limits<double>::lowest(),
        std::numeric_limits<double>::min(),
        std::numeric_limits<double>::denorm_min(),
        std::numeric_limits<double>::infinity(),
        -std::numeric_limits<double>::infinity(),
        std::numeric_limits<double>::quiet_NaN()
    };

    for (double testValue : testValues)
    {
        if (!TestDouble(testValue))
            return 1;
    }

    std::cout << "All Double Tests Passed!\n";

    return 0;
}