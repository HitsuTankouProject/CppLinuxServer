#pragma once

#include <span>
#include <cstddef>
#include <cstdint>
#include <string>

class PacketReader
{
public:
    PacketReader(const char* buffer, std::size_t bufferSize);

    std::size_t GetReadSize() const;
    std::size_t GetRemainingSize() const;

    void Reset();

    bool TryReadBytes(char* data, std::size_t dataSize);
    bool TryReadBytesView(std::span<const char>& data, std::size_t dataSize);


    bool TryReadUInt8(std::uint8_t& value);
    bool TryReadUInt16(std::uint16_t& value);
    bool TryReadUInt32(std::uint32_t& value);
    bool TryReadUInt64(std::uint64_t& value);

    bool TryReadInt8(std::int8_t& value);
    bool TryReadInt16(std::int16_t& value);
    bool TryReadInt32(std::int32_t& value);
    bool TryReadInt64(std::int64_t& value);

    bool TryReadFloat(float& value);
    bool TryReadDouble(double& value);

    bool TryReadChar(char& value);

    bool TryReadBool(bool& value);
    
    bool TryReadString(std::string& value);

private:
    const char* buffer = nullptr;
    std::size_t bufferSize = 0;
    std::size_t offset = 0;

    template<typename T> bool TryReadFixedSize(T& value, bool (*readFunction)(const char*, std::size_t, T&))
    {
        // Check if the buffer is valid.
        if (buffer == nullptr) return false;

        // Deserialize the value at the current offset.
        if (!readFunction(buffer + offset, GetRemainingSize(), value)) return false;

        // Advance the offset after a successful read.
        offset += sizeof(T);

        return true;
    }

    
};