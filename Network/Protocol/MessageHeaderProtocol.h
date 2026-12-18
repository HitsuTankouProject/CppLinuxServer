#pragma once

#include <cstdint>
#include <cstddef>
#include "../Packet/PacketWriter.h"
#include "../Packet/PacketReader.h"

// this is for when one sending have muilt data
// using message Header to spec those data
// it only have the data's ID and size 
struct MessageHeader
{
    // this is the massage specific number, like the ID number of each message
    // might link to a enum
    std::uint16_t messageId  = 0;
    // the size of the message have(MessageData's size)
    std::uint16_t messageSize = 0;
public:
    void ResetMessageHeader()
    {
        messageId = 0;
        messageSize =0;
    }
};


class MessageHeaderProtocol
{
public:
    // two uint16_t = 4 bytes
    static constexpr std::size_t HeaderSize = 4;

    static bool TryWrite(const MessageHeader& header, PacketWriter& writer);

    static bool TryRead(MessageHeader& header, PacketReader& reader);

    static bool IsValidMessageSize(const MessageHeader& header, std::size_t remainingSize);

};