#include "TcpConnection.h"

#include <sys/socket.h>
#include <cerrno>
#include <cstddef>


// sending the chunk's data (a part of the file)
// clientSocket = during this sending which TCP Connection use
// data = the chunk's file data
// dataSize = the chunk's file data Size
bool TcpConnection::TrySendChunk(int clientSocket, const char* data, std::size_t dataSize)
{
    std::size_t totalSent = 0;

    while (totalSent < dataSize)
    {
        // 1. put the data to clientSocket
        // 2. point to the start 
        // 3. get the left data not sended yet
        // 4. [MSG_NOSIGNAL] is prevents SIGPIPE from terminating the process.
        const ssize_t sentBytes = send(clientSocket, data + totalSent, dataSize - totalSent, MSG_NOSIGNAL);

        // check the send() failed or not
        if (sentBytes < 0)
        {
            // Retry if interrupted by a signal.
            if (errno == EINTR) continue;

            return false;
        }
        // no bytes were sent.
        if (sentBytes == 0) return false;

        // update the number of bytes sent.
        totalSent += static_cast<std::size_t>(sentBytes);
    }

    return true;
}


// receive the chunk's file (a part of the file)
// buffer = received chunk should put at (loaction)
// bufferSize = the received chunk whole Size
bool TcpConnection::TryReceiveChunk(int clientSocket, char* buffer, std::size_t bufferSize)
{
    std::size_t totalReceived = 0;

    while (totalReceived < bufferSize)
    {
        // receive the remaining bytes from the socket.
        // 1. receive from the target socket
        // 2. receive and write at 
        // 3. how many data left
        // 4. not receive extra flag
        const ssize_t receivedBytes = recv(clientSocket, buffer + totalReceived, bufferSize - totalReceived, 0);

        // check is this time receive fail or not.
        if (receivedBytes < 0)
        {
            // retry if interrupted by a signal.
            if (errno == EINTR) continue;

            return false;
        }

        // no anythings recived
        if (receivedBytes == 0) return false;

        // update the number of bytes received.
        totalReceived += static_cast<std::size_t>(receivedBytes);
    }

    return true;
}