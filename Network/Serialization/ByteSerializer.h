#pragma once

#include <cstdint>
#include <cstddef>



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



};