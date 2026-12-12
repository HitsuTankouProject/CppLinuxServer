#include <iostream>
#include <string>
#include <vector>
#include <cstdint>

#include "Network/Serialization/ByteSerializer.h"

bool TestString(const std::string& originalValue)
{
    constexpr std::size_t headerSize = sizeof(std::uint32_t);

    std::vector<char> buffer(headerSize + originalValue.size());

    // Serialize the original string.
    if (!ByteSerializer::TryWriteString(
        originalValue, buffer.data(), buffer.size()))
    {
        std::cout << "Write String Failed!\n";
        return false;
    }

    // Deserialize the string.
    std::string decodedValue;

    if (!ByteSerializer::TryReadString(
        buffer.data(), buffer.size(), decodedValue))
    {
        std::cout << "Read String Failed!\n";
        return false;
    }

    // Compare the original and decoded strings.
    if (originalValue != decodedValue)
    {
        std::cout << "Round-trip Test Failed!\n";
        return false;
    }

    std::cout << "Original Size: "
              << originalValue.size() << " Bytes\n";

    std::cout << "Decoded Size: "
              << decodedValue.size() << " Bytes\n";

    // Display short strings only.
    if (originalValue.size() <= 32)
    {
        std::cout << "Original Value: " << originalValue << '\n';
        std::cout << "Decoded Value: " << decodedValue << '\n';
    }

    std::cout << "Round-trip Test Successful!\n";
    std::cout << "----------------------------------------\n";

    return true;
}

int main()
{
    const std::string testValues[] =
    {
        "",
        "A",
        "Hello",
        "Hello World!",
        "こんにちは",
        "你好世界",
        "😀",
        "Hello 世界 😀",
        std::string("ABC\0DEF", 7),
        std::string(255, 'A'),
        std::string(256, 'B'),
        std::string(65535, 'C'),
        std::string(65536, 'D'),
        std::string(1000000, 'E')
    };

    for (const std::string& testValue : testValues)
    {
        if (!TestString(testValue))
            return 1;
    }

    std::cout << "All String Tests Passed!\n";

    return 0;
}