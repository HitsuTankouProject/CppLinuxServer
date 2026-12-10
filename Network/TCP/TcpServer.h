#pragma once

#include <cstdint>
#include <netinet/in.h>

class TcpServer
{
public:
    // Set Up the Port
    explicit TcpServer(std::uint16_t port);
    ~TcpServer();

    TcpServer(const TcpServer&) = delete;
    TcpServer& operator=(const TcpServer&) = delete;

    // building, Bind and Listen
    bool Start();

    // Accept the connection from the client
    int AcceptClient(sockaddr_in& clientAddress);

    // Stop the Listening Socket(Close it)
    void Stop();

private:
    std::uint16_t listenPort;

    int serverSocket = -1;

    static constexpr int maxPendingConnections = 128;
};