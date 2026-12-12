#include "PacketHeaderProtocol.h"

// it just for writing the header data only
bool PacketHeaderProtocol::TryWrite(const PacketHeader& header, PacketWriter& writer)
{
    // Check if there is enough space for the entire header.
    if (writer.GetRemainingSize() < HeaderSize) return false;

    // Serialize each header field in order.
    return writer.TryWriteUInt32(header.sequenceNumber) &&
           writer.TryWriteUInt8(header.totalSendCount) &&
           writer.TryWriteUInt8(header.currentSendIndex) &&
           writer.TryWriteUInt16(header.payloadSize);
}

bool PacketHeaderProtocol::TryRead(PacketHeader& header, PacketReader& reader)
{
    // Check if the entire header is available.
    if (reader.GetRemainingSize() < HeaderSize) return false;

    PacketHeader decodedHeader{};

    // Deserialize each header field in order.
    if (!reader.TryReadUInt32(decodedHeader.sequenceNumber) ||
        !reader.TryReadUInt8(decodedHeader.totalSendCount) ||
        !reader.TryReadUInt8(decodedHeader.currentSendIndex) ||
        !reader.TryReadUInt16(decodedHeader.payloadSize))
        return false;

    // Update the output after successful deserialization.
    header = decodedHeader;

    return true;
}

bool PacketHeaderProtocol::IsValidHeader(const PacketHeader& header)
{
    // The packet must be sent at least once.
    if (header.totalSendCount == 0) return false;

    // The send index starts from one.
    if (header.currentSendIndex == 0) return false;

    // The send index must not exceed the total send count.
    if (header.currentSendIndex > header.totalSendCount) return false;

    return true;
}

// Whole size will be packetHeader.size + the data's size
// the packetHeader.size is fixed
bool PacketHeaderProtocol::IsValidPacketSize(const PacketHeader& header, std::size_t receivedSize)
{
    constexpr std::size_t headerSize = HeaderSize;

    // Check if the entire header is available.
    if (receivedSize < headerSize) return false;

    // Calculate the actual payload size.
    const std::size_t actualPayloadSize = receivedSize - headerSize;

    // Verify that the declared payload size matches.
    return header.payloadSize == actualPayloadSize;
}