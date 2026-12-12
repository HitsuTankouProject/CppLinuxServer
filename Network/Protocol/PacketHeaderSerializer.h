#pragma once

#include <cstddef>
#include "PacketHeader.h"
#include "../Packet/PacketWriter.h"
#include "../Packet/PacketReader.h"

class PacketHeaderSerializer
{
public:
    static constexpr std::size_t HeaderSize = 8;

    static bool TryWrite(const PacketHeader& header, PacketWriter& writer);
    static bool TryRead(PacketHeader& header, PacketReader& reader);
    
};