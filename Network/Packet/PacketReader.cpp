#include "PacketReader.h"
#include "../Serialization/ByteSerializer.h"
#include <cstring>

// bufferSize is more like the data size
PacketReader::PacketReader(const char* buffer, std::size_t bufferSize)
    : buffer(buffer), bufferSize(bufferSize)
{
}

std::size_t PacketReader::GetReadSize() const
{
    return offset;
}

std::size_t PacketReader::GetRemainingSize() const
{
    return bufferSize - offset;
}

void PacketReader::Reset()
{
    offset = 0;
}

// this is for copying the data
// need to sure the data should not be nullptr
// char* data is the data addreess of the copied data put
bool PacketReader::TryReadBytes(char* data, std::size_t dataSize)
{
    // Check if the source buffer is valid.
    if (buffer == nullptr) return false;

    // Check if enough data remains in the buffer.
    if (dataSize > GetRemainingSize()) return false;

    // if data size's is 0 then didn't need to copy
    if (dataSize == 0) return true;

    // the data address must not be nullptr
    // otherwise it will take a wrong or non effect address and put the copied data in
    // or just return error
    if (data == nullptr) return false;

    // Copy the raw bytes into the destination buffer.
    std::memmove(data, buffer + offset, dataSize);

    // Advance the offset after a successful read.
    offset += dataSize;

    return true;
}

// this is for the lock on the view part of the primitive data
bool PacketReader::TryReadBytesView(std::span<const char>& data, std::size_t dataSize)
{
    // Check if the source buffer is valid.
    if (buffer == nullptr) return false;

    // Check if enough data remains in the buffer.
    if (dataSize > GetRemainingSize()) return false;

    // buffer + offset = that data start + the data have been looked(offset)
    // = the starting address of the unread data.
    // dataSize = the number of bytes we want to view.
    data = std::span<const char>(buffer + offset, dataSize);

    // update the offset
    offset += dataSize;

    return true;
}


bool PacketReader::TryReadUInt8(std::uint8_t& value)
{
    return TryReadFixedSize(value, ByteSerializer::TryReadUInt8);
}

bool PacketReader::TryReadUInt16(std::uint16_t& value)
{
    return TryReadFixedSize(value, ByteSerializer::TryReadUInt16);
}

bool PacketReader::TryReadUInt32(std::uint32_t& value)
{
    return TryReadFixedSize(value, ByteSerializer::TryReadUInt32);
}

bool PacketReader::TryReadUInt64(std::uint64_t& value)
{
    return TryReadFixedSize(value, ByteSerializer::TryReadUInt64);
}

bool PacketReader::TryReadInt8(std::int8_t& value)
{
    return TryReadFixedSize(value, ByteSerializer::TryReadInt8);
}

bool PacketReader::TryReadInt16(std::int16_t& value)
{
    return TryReadFixedSize(value, ByteSerializer::TryReadInt16);
}

bool PacketReader::TryReadInt32(std::int32_t& value)
{
    return TryReadFixedSize(value, ByteSerializer::TryReadInt32);
}

bool PacketReader::TryReadInt64(std::int64_t& value)
{
    return TryReadFixedSize(value, ByteSerializer::TryReadInt64);
}

bool PacketReader::TryReadFloat(float& value)
{
    return TryReadFixedSize(value, ByteSerializer::TryReadFloat);
}

bool PacketReader::TryReadDouble(double& value)
{
    return TryReadFixedSize(value, ByteSerializer::TryReadDouble);
}

bool PacketReader::TryReadChar(char& value)
{
    return TryReadFixedSize(value, ByteSerializer::TryReadChar);
}

bool PacketReader::TryReadBool(bool& value)
{
    // Check if the buffer is valid.
    if (buffer == nullptr) return false;

    // Deserialize the boolean value.
    if (!ByteSerializer::TryReadBool(buffer + offset, GetRemainingSize(), value)) return false;

    // A serialized boolean always occupies one byte.
    // the bool data will send in 1 byte
    offset += sizeof(std::uint8_t);

    return true;
}

bool PacketReader::TryReadString(std::string& value)
{
    // Check if the buffer is valid.
    if (buffer == nullptr) return false;

    // Deserialize the string at the current offset.
    if (!ByteSerializer::TryReadString(buffer + offset, GetRemainingSize(), value)) return false;

    // Advance past the length header and string data.
    offset += sizeof(std::uint32_t) + value.size();

    return true;
}