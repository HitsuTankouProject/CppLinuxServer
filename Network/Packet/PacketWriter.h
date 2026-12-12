#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

class PacketWriter
{
public:
    PacketWriter(char* buffer, std::size_t bufferSize);

    std::size_t GetWrittenSize() const;
    std::size_t GetRemainingSize() const;

    void Reset();

    bool TryWriteBytes(const char* data, std::size_t dataSize);

    bool TryWriteUInt8(std::uint8_t value);
    bool TryWriteUInt16(std::uint16_t value);
    bool TryWriteUInt32(std::uint32_t value);
    bool TryWriteUInt64(std::uint64_t value);

    bool TryWriteInt8(std::int8_t value);
    bool TryWriteInt16(std::int16_t value);
    bool TryWriteInt32(std::int32_t value);
    bool TryWriteInt64(std::int64_t value);

    bool TryWriteFloat(float value);
    bool TryWriteDouble(double value);

    bool TryWriteChar(char value);

    bool TryWriteBool(bool value);

    bool TryWriteString(const std::string& value);

private:
    char* buffer = nullptr;
    std::size_t bufferSize = 0;
    std::size_t offset = 0;

    // it is the common part of each write data t]o buffer
    // but cant use in string
    // sizeof(std::string) != the size is unfixable
    template<typename T> bool TryWriteFixedSize(T value, bool (*writeFunction)(T, char*, std::size_t))
    {
        // Check if the buffer is valid.
        if (buffer == nullptr) return false;

        // Serialize the value at the current offset.
        if (!writeFunction(value, buffer + offset, GetRemainingSize())) return false;

        // Update the offset after a successful write.
        offset += sizeof(T);

        return true;
    }

};