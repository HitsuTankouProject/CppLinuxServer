#include <iostream>
#include <cstdint>
#include <limits>
#include "Network/Serialization/ByteSerializer.h"

template<typename T>
bool TestValue(
    T originalValue,
    bool (*writeFunction)(T, char*, std::size_t),
    bool (*readFunction)(const char*, std::size_t, T&))
{
    char buffer[sizeof(T)]{};
    T decodedValue = 0;

    if (!writeFunction(originalValue, buffer, sizeof(buffer)))
    {
        std::cout << "Serialization Failed: "
                  << static_cast<std::int64_t>(originalValue)
                  << '\n';

        return false;
    }

    if (!readFunction(buffer, sizeof(buffer), decodedValue))
    {
        std::cout << "Deserialization Failed\n";
        return false;
    }

    if (originalValue != decodedValue)
    {
        std::cout << "Round-trip Failed\n";

        std::cout << "Original: "
                  << static_cast<std::int64_t>(originalValue)
                  << '\n';

        std::cout << "Decoded: "
                  << static_cast<std::int64_t>(decodedValue)
                  << '\n';

        return false;
    }

    return true;
}

int main()
{
    // ==================== Int8 ====================

    for (int i = -128; i <= 127; ++i)
    {
        if (!TestValue(
            static_cast<std::int8_t>(i),
            ByteSerializer::TryWriteInt8,
            ByteSerializer::TryReadInt8))
            return 1;
    }

    std::cout << "All 256 Int8 Tests Passed!\n";

    // ==================== Int16 ====================

    for (std::int32_t i = -32768; i <= 32767; ++i)
    {
        if (!TestValue(
            static_cast<std::int16_t>(i),
            ByteSerializer::TryWriteInt16,
            ByteSerializer::TryReadInt16))
            return 1;
    }

    std::cout << "All 65536 Int16 Tests Passed!\n";

    // ==================== Int32 ====================

    const std::int32_t int32TestValues[] =
    {
        std::numeric_limits<std::int32_t>::min(),
        -1000000,
        -65536,
        -256,
        -1,
        0,
        1,
        255,
        256,
        65536,
        1000000,
        std::numeric_limits<std::int32_t>::max()
    };

    for (const auto value : int32TestValues)
    {
        if (!TestValue(
            value,
            ByteSerializer::TryWriteInt32,
            ByteSerializer::TryReadInt32))
            return 1;
    }

    std::cout << "All Int32 Tests Passed!\n";

    // ==================== Int64 ====================

    const std::int64_t int64TestValues[] =
    {
        std::numeric_limits<std::int64_t>::min(),
        -1000000000000LL,
        -4294967296LL,
        -65536,
        -1,
        0,
        1,
        65536,
        4294967296LL,
        1000000000000LL,
        std::numeric_limits<std::int64_t>::max()
    };

    for (const auto value : int64TestValues)
    {
        if (!TestValue(
            value,
            ByteSerializer::TryWriteInt64,
            ByteSerializer::TryReadInt64))
            return 1;
    }

    std::cout << "All Int64 Tests Passed!\n";

    std::cout << "--------------------------------\n";
    std::cout << "All Signed Integer Tests Passed!\n";

    return 0;
}