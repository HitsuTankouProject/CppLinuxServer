#pragma once

#include <cstdint>

enum class SocketIOResult : std::uint8_t
{
    Success = 0,    // data transfor success
    WouldBlock,     // cant recive
    Disconnected,   //client disconnected
    Error           // others reason that it cant be success
};