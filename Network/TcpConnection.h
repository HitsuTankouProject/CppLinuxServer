#pragma once

#include <cstddef>
#include <netinet/in.h>

class TcpConnection
{
public:
    explicit TcpConnection(int clientSocket, const sockaddr_in& clientAddress );

    ~TcpConnection();

    TcpConnection(const TcpConnection&) = delete;
    TcpConnection& operator=(const TcpConnection&) = delete;

    bool IsConnected() const;

    int GetSocket() const;

    const sockaddr_in& GetClientAddress() const;

    bool TrySendAll(const char* data, std::size_t dataSize);

    bool TryReceiveExact(char* buffer, std::size_t bufferSize);

    void Close();

private:
    int clientSocket = -1;

    sockaddr_in clientAddress{};
};