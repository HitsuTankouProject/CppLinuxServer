#include "PacketHeaderValidator.h"
#include "PacketHeaderSerializer.h"

bool PacketHeaderValidator::IsValidHeader(const PacketHeader& header)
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
bool PacketHeaderValidator::IsValidPacketSize(const PacketHeader& header, std::size_t receivedSize)
{
    constexpr std::size_t headerSize = PacketHeaderSerializer::HeaderSize;

    // Check if the entire header is available.
    if (receivedSize < headerSize) return false;

    // Calculate the actual payload size.
    const std::size_t actualPayloadSize = receivedSize - headerSize;

    // Verify that the declared payload size matches.
    return header.payloadSize == actualPayloadSize;
}