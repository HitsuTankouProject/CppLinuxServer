#pragma once

#include <cstdint>
#include <cstddef>
#include <bit>
#include <string>

class ByteSerializer
{
public:

    static bool TryWriteUInt8(std::uint8_t value, char* buffer, std::size_t bufferSize);
    static bool TryReadUInt8(const char* buffer, std::size_t bufferSize, std::uint8_t& value);

    static bool TryWriteUInt16( std::uint16_t value, char* buffer, std::size_t bufferSize );
    static bool TryReadUInt16( const char* buffer, std::size_t bufferSize, std::uint16_t& value);

    static bool TryWriteUInt32(std::uint32_t value, char* buffer, std::size_t bufferSize);
    static bool TryReadUInt32(const char* buffer, std::size_t bufferSize, std::uint32_t& value);

    static bool TryWriteUInt64(std::uint64_t value, char* buffer,std::size_t bufferSize);
    static bool TryReadUInt64(const char* buffer, std::size_t bufferSize, std::uint64_t& value);

    static bool TryWriteInt8(std::int8_t value, char* buffer, std::size_t bufferSize);
    static bool TryReadInt8(const char* buffer, std::size_t bufferSize, std::int8_t& value);

    static bool TryWriteInt16(std::int16_t value, char* buffer, std::size_t bufferSize);
    static bool TryReadInt16(const char* buffer, std::size_t bufferSize, std::int16_t& value);

    static bool TryWriteInt32(std::int32_t value, char* buffer, std::size_t bufferSize);
    static bool TryReadInt32(const char* buffer, std::size_t bufferSize, std::int32_t& value);

    static bool TryWriteInt64(std::int64_t value, char* buffer, std::size_t bufferSize);
    static bool TryReadInt64(const char* buffer, std::size_t bufferSize, std::int64_t& value);
    
    static bool TryWriteFloat(float value, char* buffer, std::size_t bufferSize);
    static bool TryReadFloat(const char* buffer, std::size_t bufferSize, float& value);

    static bool TryWriteDouble(double value, char* buffer, std::size_t bufferSize);
    static bool TryReadDouble(const char* buffer, std::size_t bufferSize, double& value);

    static bool TryWriteBool(bool value, char* buffer, std::size_t bufferSize);
    static bool TryReadBool(const char* buffer, std::size_t bufferSize, bool& value);

    static bool TryWriteChar(char value, char* buffer, std::size_t bufferSize);
    static bool TryReadChar(const char* buffer, std::size_t bufferSize, char& value);

    static bool TryWriteString(const std::string& value, char* buffer, std::size_t bufferSize);
    static bool TryReadString(const char* buffer, std::size_t bufferSize, std::string& value);

};