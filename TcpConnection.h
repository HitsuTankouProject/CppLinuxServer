#pragma once

#include <cstddef>

class TcpConnection
{
public:

    // sending the chunk's data (a part of the file)
    // clientSocket = during this sending which TCP Connection use
    // data = the chunk's file data
    // dataSize = the chunk's file data Size
    static bool TrySendChunk(int clientSocket, const char* data, std::size_t dataSize);

    // receive the chunk's file (a part of the file)
    // buffer = received chunk should put at (loaction)
    // bufferSize = the received chunk whole Size
    static bool TryReceiveChunk(int clientSocket, char* buffer,std::size_t bufferSize);
};