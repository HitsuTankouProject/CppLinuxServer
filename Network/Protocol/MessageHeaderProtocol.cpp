#include "MessageHeaderProtocol.h"


bool MessageHeaderProtocol::TryWrite(const MessageHeader& header, PacketWriter& writer)
{
    // Check if there is enough space for the entire header.
    if (writer.GetRemainingSize() < HeaderSize)return false;

    // Serialize each header field in order.
    return writer.TryWriteUInt16(header.messageId) && writer.TryWriteUInt16(header.messageSize);
}

bool MessageHeaderProtocol::TryRead(MessageHeader& header, PacketReader& reader)
{
    // Check if the entire header is available.
    if (reader.GetRemainingSize() < HeaderSize)return false;

    MessageHeader decodedHeader{};

    // Deserialize each header field in order.
    if (!reader.TryReadUInt16(decodedHeader.messageId) || !reader.TryReadUInt16(decodedHeader.messageSize)) return false;

    // Update the output after successful deserialization.
    header = decodedHeader;

    return true;
}

bool MessageHeaderProtocol::IsValidMessageSize(const MessageHeader& header, std::size_t remainingSize)
{
    // Check if enough data remains for the current message.
    return header.messageSize <= remainingSize;
}