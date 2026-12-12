#include "PacketHeaderSerializer.h"

// it just for writing the header data only
bool PacketHeaderSerializer::TryWrite(const PacketHeader& header, PacketWriter& writer)
{
    // Check if there is enough space for the entire header.
    if (writer.GetRemainingSize() < HeaderSize) return false;

    // Serialize each header field in order.
    return writer.TryWriteUInt32(header.sequenceNumber) &&
           writer.TryWriteUInt8(header.totalSendCount) &&
           writer.TryWriteUInt8(header.currentSendIndex) &&
           writer.TryWriteUInt16(header.payloadSize);
}

bool PacketHeaderSerializer::TryRead(PacketHeader& header, PacketReader& reader)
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