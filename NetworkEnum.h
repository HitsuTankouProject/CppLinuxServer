#pragma once

#include <cstdint>

enum class NetworkResult : std::uint8_t
{
    Fail    = 0x00,
    Success = 0x01,
    Error   = 0x02
};

enum class AccountResult : std::uint8_t
{
    Success = 0x00,

    // Account
    AccountNotFound = 0x01,
    AccountAlreadyExists = 0x02,
    InvalidPassword = 0x03,

    // Session
    InvalidSession = 0x04,
    SessionExpired = 0x05,
    AlreadyLoggedIn = 0x06,
    SessionAlreadyExists = 0x09,
    SessionNotFound = 0x0A,

    // Server
    DatabaseError = 0x07,
    InternalError = 0x08
};