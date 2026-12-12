#include "PacketWriter.h"
#include "../Serialization/ByteSerializer.h"
#include <cstring>

PacketWriter::PacketWriter(char* buffer, std::size_t bufferSize)
    : buffer(buffer), bufferSize(bufferSize)
{
}

std::size_t PacketWriter::GetWrittenSize() const
{
    return offset;
}

// get how many bytes(volume) can write
std::size_t PacketWriter::GetRemainingSize() const
{
    return bufferSize - offset;
}

void PacketWriter::Reset()
{
    offset = 0;
}

bool PacketWriter::TryWriteBytes(const char* data, std::size_t dataSize)
{
    // Check if the destination buffer is valid.
    if (buffer == nullptr) return false;

    // Check if there is enough remaining space.
    if (dataSize > GetRemainingSize()) return false;

    // Allow empty data.
    if (dataSize == 0) return true;

    // Check if the source data is valid.
    if (data == nullptr) return false;

    // Copy the raw bytes into the buffer.
    std::memmove(buffer + offset, data, dataSize);

    // Advance the offset after a successful write.
    offset += dataSize;

    return true;
}

bool PacketWriter::TryWriteUInt8(std::uint8_t value)
{
    return TryWriteFixedSize(value, ByteSerializer::TryWriteUInt8);
}

bool PacketWriter::TryWriteUInt16(std::uint16_t value)
{
    return TryWriteFixedSize(value, ByteSerializer::TryWriteUInt16);
}

bool PacketWriter::TryWriteUInt32(std::uint32_t value)
{
    return TryWriteFixedSize(value, ByteSerializer::TryWriteUInt32);
}

bool PacketWriter::TryWriteUInt64(std::uint64_t value)
{
    return TryWriteFixedSize(value, ByteSerializer::TryWriteUInt64);
}

bool PacketWriter::TryWriteInt8(std::int8_t value)
{
    return TryWriteFixedSize(value, ByteSerializer::TryWriteInt8);
}

bool PacketWriter::TryWriteInt16(std::int16_t value)
{
    return TryWriteFixedSize(value, ByteSerializer::TryWriteInt16);
}

bool PacketWriter::TryWriteInt32(std::int32_t value)
{
    return TryWriteFixedSize(value, ByteSerializer::TryWriteInt32);
}

bool PacketWriter::TryWriteInt64(std::int64_t value)
{
    return TryWriteFixedSize(value, ByteSerializer::TryWriteInt64);
}

bool PacketWriter::TryWriteFloat(float value)
{
    return TryWriteFixedSize(value, ByteSerializer::TryWriteFloat);
}

bool PacketWriter::TryWriteDouble(double value)
{
    return TryWriteFixedSize(value, ByteSerializer::TryWriteDouble);
}

bool PacketWriter::TryWriteChar(char value)
{
    return TryWriteFixedSize(value, ByteSerializer::TryWriteChar);
}

bool PacketWriter::TryWriteBool(bool value)
{
    if (buffer == nullptr)return false;

    // Serialize the boolean value at the current offset.
    if (!ByteSerializer::TryWriteBool(value, buffer + offset, GetRemainingSize())) return false;

    // A serialized boolean always occupies one byte.
    // send and recive using 1 byte
    offset += sizeof(std::uint8_t);

    return true;
}

bool PacketWriter::TryWriteString(const std::string& value)
{
    if (buffer == nullptr) return false;

    // Serialize the string at the current offset.
    if (!ByteSerializer::TryWriteString(value, buffer + offset, GetRemainingSize()))return false;

    // Advance past the length header and string data.
    // head(the data size) + tail(the data)
    offset += sizeof(std::uint32_t) + value.size();

    return true;
}