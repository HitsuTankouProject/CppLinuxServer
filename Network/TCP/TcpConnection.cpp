#include "TcpConnection.h"
#include "TcpSocketIO.h"

#include <unistd.h>
#include <iostream>

TcpConnection::TcpConnection( int clientSocket, const sockaddr_in& clientAddress)
    : clientSocket(clientSocket), clientAddress(clientAddress)
{
}

TcpConnection::~TcpConnection()
{
    Close();
    std::cout << "TcpConnection destroyed\n";

}

bool TcpConnection::IsConnected() const
{
    return clientSocket >= 0;
}

int TcpConnection::GetSocket() const
{
    return clientSocket;
}

const sockaddr_in& TcpConnection::GetClientAddress() const
{
    return clientAddress;
}

bool TcpConnection::TrySendAll(const char* data, std::size_t dataSize)
{
    if (!IsConnected()) return false;

    return TcpSocketIO::TrySendAll( clientSocket, data, dataSize);
}

bool TcpConnection::TryReceiveExact( char* buffer, std::size_t bufferSize)
{
    if (!IsConnected()) return false;

    return TcpSocketIO::TryReceiveExact( clientSocket, buffer, bufferSize);
}

void TcpConnection::Close()
{
    if (clientSocket >= 0)
    {
        close(clientSocket);
        clientSocket = -1;
    }
}