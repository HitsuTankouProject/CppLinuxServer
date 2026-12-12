#pragma once

#include <cstddef>
#include "PacketHeader.h"

// this is a checker class
// it will use for checking the packet Header, it pass or not
class PacketHeaderValidator
{
public:

    // checking the value in side the Header
    static bool IsValidHeader(const PacketHeader& header);

    // checking the data size of the packet Header told is right or not
    static bool IsValidPacketSize(const PacketHeader& header, std::size_t receivedSize);
};