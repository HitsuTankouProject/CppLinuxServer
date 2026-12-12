#include "ByteSerializer.h"
#include <cstring>
#include <limits>

// Convert a uint8_t value into a single byte.
bool ByteSerializer::TryWriteUInt8(std::uint8_t value, char* buffer, std::size_t bufferSize)
{
    // Check if the buffer is valid and has enough capacity.
    if (buffer == nullptr || bufferSize < sizeof(std::uint8_t))
        return false;

    // Store the byte directly without shifting.
    buffer[0] = static_cast<char>(value);
    // trying to push in other pc
    return true;
}

// Convert a single byte into a uint8_t value.
bool ByteSerializer::TryReadUInt8(const char* buffer, std::size_t bufferSize, std::uint8_t& value)
{
    // Check if the buffer is valid and contains enough data.
    if (buffer == nullptr || bufferSize < sizeof(std::uint8_t))
        return false;

    // Read the byte directly as an unsigned integer.
    value = static_cast<std::uint8_t>(buffer[0]);

    return true;
}

// baiscaly just spec the data to high and low char part(8 + 8 bits)(1+1 byte)
// the bufferSize should be at least 16 bits(2 bytes)
bool ByteSerializer::TryWriteUInt16(std::uint16_t value, char* buffer, std::size_t bufferSize)
{
    // Check if the buffer is valid and has enough capacity.
    // 
    if (buffer == nullptr || bufferSize < sizeof(std::uint16_t))
        return false;

    // if the value = 00000011 11011011

    // Store the high byte. 
    // 00000011 11011011 => 00000000 00000011
    // 00000000 00000011 & 00000000 11111111
    // => 00000011
    buffer[0] = static_cast<char>((value >> 8) & 0xFF);

    // Store the low byte.
    // 00000011 11011011 & 00000000 11111111
    // => 00000000 11011011
    buffer[1] = static_cast<char>(value & 0xFF);

    return true;
}

// reGroup to be the uint16_t type
// buffer => buffer pointer
// value => return result
bool ByteSerializer::TryReadUInt16(const char* buffer, std::size_t bufferSize, std::uint16_t& value)
{
    // Check if the buffer is valid and contains enough data.
    if (buffer == nullptr || bufferSize < sizeof(std::uint16_t))
        return false;

    // Extract the high byte and the low byte.
    std::uint8_t highByte = static_cast<std::uint8_t>(buffer[0]);
    std::uint8_t lowByte = static_cast<std::uint8_t>(buffer[1]);

    // Shift the high byte left by 8 bits and combine both bytes.
    // 1. build 2 empty uint16_t
    // one uint16_t hight = highByte 0x00
    // one uint16_t low = 0x00 lowByte
    // 2. hight | low => only both bits are 0 => return 0
    value = static_cast<std::uint16_t>((highByte << 8) | lowByte);

    return true;
}

// baiscaly just spec the data to each char part
// uint32_t ver 
bool ByteSerializer::TryWriteUInt32(std::uint32_t value, char* buffer, std::size_t bufferSize)
{
    // Check if the buffer is valid and has enough capacity.
    if (buffer == nullptr || bufferSize < sizeof(std::uint32_t))
        return false;

    buffer[0] = static_cast<char>((value >> 24) & 0xFF);
    buffer[1] = static_cast<char>((value >> 16) & 0xFF);
    buffer[2] = static_cast<char>((value >> 8) & 0xFF);
    buffer[3] = static_cast<char>(value & 0xFF);

    return true;
}

// reGroup to be the uint32_t type
bool ByteSerializer::TryReadUInt32(const char* buffer, std::size_t bufferSize, std::uint32_t& value)
{
    // Check if the buffer is valid and contains enough data.
    if (buffer == nullptr || bufferSize < sizeof(std::uint32_t))
        return false;

    // Extract the high byte and the low byte.
    std::uint8_t firstByte = static_cast<std::uint8_t>(buffer[0]);
    std::uint8_t secondByte = static_cast<std::uint8_t>(buffer[1]);
    std::uint8_t thirdByte  = static_cast<std::uint8_t>(buffer[2]);
    std::uint8_t fourthByte = static_cast<std::uint8_t>(buffer[3]);

    // Shift the high byte left by 8 bits and combine both bytes.
    value = (static_cast<std::uint32_t>(firstByte) << 24) |
            (static_cast<std::uint32_t>(secondByte) << 16) |
            (static_cast<std::uint32_t>(thirdByte) << 8) |
             static_cast<std::uint32_t>(fourthByte);

    return true;
}

// baiscaly just spec the data to each char part
// uint64_t ver 
bool ByteSerializer::TryWriteUInt64(std::uint64_t value, char* buffer, std::size_t bufferSize)
{
    // Check if the buffer is valid and has enough capacity.
    if (buffer == nullptr || bufferSize < sizeof(std::uint64_t))
        return false;

    buffer[0] = static_cast<char>((value >> 56) & 0xFF);
    buffer[1] = static_cast<char>((value >> 48) & 0xFF);
    buffer[2] = static_cast<char>((value >> 40) & 0xFF);
    buffer[3] = static_cast<char>((value >> 32) & 0xFF);
    buffer[4] = static_cast<char>((value >> 24) & 0xFF);
    buffer[5] = static_cast<char>((value >> 16) & 0xFF);
    buffer[6] = static_cast<char>((value >> 8) & 0xFF);
    buffer[7] = static_cast<char>(value & 0xFF);

    return true;
}

// reGroup to be the uint64_t type
bool ByteSerializer::TryReadUInt64(const char* buffer, std::size_t bufferSize, std::uint64_t& value)
{
    // Check if the buffer is valid and contains enough data.
    if (buffer == nullptr || bufferSize < sizeof(std::uint64_t))
        return false;

    // Extract the high byte and the low byte.
    std::uint16_t firstPart = static_cast<std::uint16_t>(
        ( static_cast<std::uint8_t>(buffer[0]) << 8) |  static_cast<std::uint8_t>(buffer[1]));
    std::uint16_t secondPart = static_cast<std::uint16_t>(
        ( static_cast<std::uint8_t>(buffer[2]) << 8) |  static_cast<std::uint8_t>(buffer[3]));
    std::uint16_t thirdPart = static_cast<std::uint16_t>(
        ( static_cast<std::uint8_t>(buffer[4]) << 8) |  static_cast<std::uint8_t>(buffer[5]));
    std::uint16_t fourthPart = static_cast<std::uint16_t>(
        ( static_cast<std::uint8_t>(buffer[6]) << 8) |  static_cast<std::uint8_t>(buffer[7]));


    // Shift the high byte left by 8 bits and combine both bytes.
    value = (static_cast<std::uint64_t>(firstPart) << 48) |
            (static_cast<std::uint64_t>(secondPart) << 32) |
            (static_cast<std::uint64_t>(thirdPart) << 16) |
             static_cast<std::uint64_t>(fourthPart);

    return true;
}

bool ByteSerializer::TryWriteInt8(std::int8_t value, char* buffer, std::size_t bufferSize)
{
    // the data didnt change any, so can use it as well
    return TryWriteUInt8(static_cast<std::uint8_t>(value), buffer, bufferSize);
}

bool ByteSerializer::TryReadInt8(const char* buffer, std::size_t bufferSize, std::int8_t& value)
{
    // got the unsignedValue first
    std::uint8_t unsignedValue = 0;
    if (!TryReadUInt8(buffer, bufferSize, unsignedValue)) return false;
    // then change the type
    // the data are the same but the reading instruction different
    value = static_cast<std::int8_t>(unsignedValue);

    return true;
}

bool ByteSerializer::TryWriteInt16(std::int16_t value, char* buffer, std::size_t bufferSize)
{
    // the data didnt change any, so can use it as well
    return TryWriteUInt16(static_cast<std::uint16_t>(value), buffer, bufferSize);
}
bool ByteSerializer::TryReadInt16(const char* buffer, std::size_t bufferSize, std::int16_t& value)
{
    // got the unsignedValue first
    std::uint16_t unsignedValue = 0;
    if (!TryReadUInt16(buffer, bufferSize, unsignedValue)) return false;
    // then change the type
    // the data are the same but the reading instruction different
    value = static_cast<std::int16_t>(unsignedValue);

    return true;
}

bool ByteSerializer::TryWriteInt32(std::int32_t value, char* buffer, std::size_t bufferSize)
{
    // the data didnt change any, so can use it as well
    return TryWriteUInt32(static_cast<std::uint32_t>(value), buffer, bufferSize);
}
bool ByteSerializer::TryReadInt32(const char* buffer, std::size_t bufferSize, std::int32_t& value)
{
    // got the unsignedValue first
    std::uint32_t unsignedValue = 0;
    if (!TryReadUInt32(buffer, bufferSize, unsignedValue)) return false;
    // then change the type
    // the data are the same but the reading instruction different
    value = static_cast<std::int32_t>(unsignedValue);

    return true;
}

bool ByteSerializer::TryWriteInt64(std::int64_t value, char* buffer, std::size_t bufferSize)
{
    // the data didnt change any, so can use it as well
    return TryWriteUInt64(static_cast<std::uint64_t>(value), buffer, bufferSize);
}
bool ByteSerializer::TryReadInt64(const char* buffer, std::size_t bufferSize, std::int64_t& value)
{
    // got the unsignedValue first
    std::uint64_t unsignedValue = 0;
    if (!TryReadUInt64(buffer, bufferSize, unsignedValue)) return false;
    // then change the type
    // the data are the same but the reading instruction different
    value = static_cast<std::int64_t>(unsignedValue);

    return true;
}

// float => Sign(1 bit) + Exponent(8 bits)+ Fraction(23 bits)
// Exponent = the . in where (using left shift)
// Fraction = the whole data
// if the Fraction = 123456789 and the Exponent = 4
// data => 123.456789 (just a example)
bool ByteSerializer::TryWriteFloat(float value, char* buffer, std::size_t bufferSize)
{
    // Preserve the original bit pattern of the float value.
    std::uint32_t unsignedValue = std::bit_cast<std::uint32_t>(value);

    // Serialize the bit pattern in big-endian byte order.
    return TryWriteUInt32(unsignedValue, buffer, bufferSize);
}

bool ByteSerializer::TryReadFloat(const char* buffer, std::size_t bufferSize, float& value)
{
    // Read the original 32-bit pattern from the buffer.
    std::uint32_t unsignedValue = 0;

    if (!TryReadUInt32(buffer, bufferSize, unsignedValue)) return false;
    // Reinterpret the bit pattern as a float without changing its bits.
    value = std::bit_cast<float>(unsignedValue);
    return true;
}

// different of the float and double
// double is 64 bits
// double's Exponent = 11 bits, Fraction = 52 bit
bool ByteSerializer::TryWriteDouble(double value, char* buffer, std::size_t bufferSize)
{
    std::uint64_t unsignedValue = std::bit_cast<std::uint64_t>(value);

    // Serialize the bit pattern in big-endian byte order.
    return TryWriteUInt64(unsignedValue, buffer, bufferSize);
}

bool ByteSerializer::TryReadDouble(const char* buffer, std::size_t bufferSize, double& value)
{
    std::uint64_t unsignedValue = 0;
    if (!TryReadUInt64(buffer, bufferSize, unsignedValue)) return false;
    value = std::bit_cast<double>(unsignedValue);

    return true;
}

// bool can use 1 bit only
// but the Socket and buffer need at least 1 byte(8 bits) 
bool ByteSerializer::TryWriteBool(bool value, char* buffer, std::size_t bufferSize)
{
    // Convert the boolean value to 0 or 1.
    std::uint8_t unsignedValue = value ? 1 : 0;

    return TryWriteUInt8(unsignedValue, buffer, bufferSize);
}

bool ByteSerializer::TryReadBool(const char* buffer, std::size_t bufferSize, bool& value)
{
    std::uint8_t unsignedValue = 0;

    if (!TryReadUInt8(buffer, bufferSize, unsignedValue))
        return false;

    // Reject invalid boolean values.
    // to prevent the data not a bool, should only be 1 or 0
    if (unsignedValue > 1) return false;

    // Convert the unsigned value back to a boolean.
    value = static_cast<bool>(unsignedValue);

    return true;
}

// only write the first 1 byte
// C++ char is 1 byte and C# is 2 byte
bool ByteSerializer::TryWriteChar(char value, char* buffer, std::size_t bufferSize)
{
    // Check if the buffer is valid and has enough capacity.
    if (buffer == nullptr || bufferSize < sizeof(char)) return false;

    // Write the character directly into the buffer.
    buffer[0] = value;

    return true;
}

// only read the first 1 byte
bool ByteSerializer::TryReadChar(const char* buffer, std::size_t bufferSize, char& value)
{
    // Check if the buffer is valid and has enough data.
    if (buffer == nullptr || bufferSize < sizeof(char)) return false;

    // Read the character directly from the buffer.
    value = buffer[0];

    return true;
}

// string to buffer
// string's size(4 bytes/32 bits) + string data (char[])
// like "Hello" -> 00 00 00 05 + [48 65 6C 6C 6F] => 4 + 5 bytes => 9 bytes
// the large string can use the file transform, like Json / xml
bool ByteSerializer::TryWriteString(const std::string& value, char* buffer, std::size_t bufferSize)
{
    // get the size of the uint32(32 bits)
    constexpr std::size_t headerSize = sizeof(std::uint32_t);

    // get the string's size(value)
    const std::size_t stringSize = value.size();

    // Check if the string length exceeds the uint32_t limit.
    if (stringSize > std::numeric_limits<std::uint32_t>::max()) return false;

    // Check if the buffer is valid and has enough capacity.
    if (buffer == nullptr || bufferSize < headerSize) return false;

    // the buffer should be enough to store the headSize as well
    // must more then 4 bytes 32 bits
    if (stringSize > bufferSize - headerSize) return false;

    // Serialize the string length.
    // already write the data size in frount the buffer head
    if (!TryWriteUInt32(static_cast<std::uint32_t>(stringSize), buffer, bufferSize))return false;

    // Copy the string data after the length header.
    // void* std::memcpy(
    // void* destination,       // the target address () 
    // const void* source,      // the source address
    // std::size_t byteCount    // the bytes need to copy
    // );
    // std::memcpy() wont check the memory size and extend the buffer autoly
    // destination should after the head(stringSize)(4 bytes)
    // because it will cover the stringSize data
    std::memcpy(buffer + headerSize, value.data(), stringSize);

    return true;
}

// becase the string lenght is not fixable
// we need to get the lenght first
bool ByteSerializer::TryReadString(const char* buffer, std::size_t bufferSize, std::string& value)
{
    constexpr std::size_t headerSize = sizeof(std::uint32_t);

    std::uint32_t stringSize = 0;

    // Read the string length from the header.
    if (!TryReadUInt32(buffer, bufferSize, stringSize)) return false;

    // Check if the buffer contains enough string data.
    if (stringSize > bufferSize - headerSize) return false;

    // Reconstruct the string from the serialized byte data.
    // value.assign(the pointer(address), byte count(the reading size))
    value.assign(buffer + headerSize, stringSize);

    return true;
}