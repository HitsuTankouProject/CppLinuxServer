#pragma once

class SocketUtility
{
public:
    SocketUtility() = delete;

    // Enable or disable non-blocking mode for a socket.
    static bool SetNonBlocking(int socket, bool enabled);

    // Check whether a socket is in non-blocking mode.
    static bool IsNonBlocking(int socket);
};