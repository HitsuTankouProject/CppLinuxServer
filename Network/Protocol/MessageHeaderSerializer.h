#pragma once

#include <cstddef>
#include "MessageHeader.h"
#include "../Packet/PacketWriter.h"
#include "../Packet/PacketReader.h"

// this is for when one sending have muilt data
// using message Header to spec those data
// it only have the data's ID and size 
class MessageHeaderSerializer
{
public:
    // two uint16_t = 4 bytes
    static constexpr std::size_t HeaderSize = 4;

    static bool TryWrite(const MessageHeader& header, PacketWriter& writer);

    static bool TryRead(MessageHeader& header, PacketReader& reader);
};