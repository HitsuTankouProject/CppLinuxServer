#include "Network/TcpServer.h"
#include "Network/TcpConnection.h"

#include <iostream>
#include <unistd.h>

int main()
{
    TcpServer tcpServer(5000);

    if (!tcpServer.Start())
        return 1;

    sockaddr_in clientAddress{};

    // Wait for a client connection.
    const int clientSocket = tcpServer.AcceptClient(clientAddress);

    if (clientSocket < 0)
        return 1;

    std::cout << "Client connected\n";

    // Prepare a buffer for receiving data.
    constexpr std::size_t bufferSize = 12;
    char buffer[bufferSize]{};

    // Receive data from the client.
    if (!TcpConnection::TryReceiveChunk(
        clientSocket, buffer, bufferSize))
    {
        close(clientSocket);
        return 1;
    }

    std::cout << "Received: ";
    std::cout.write(buffer, bufferSize);
    std::cout << '\n';

    // Send the received data back to the client.
    if (!TcpConnection::TrySendChunk(
        clientSocket, buffer, bufferSize))
    {
        close(clientSocket);
        return 1;
    }

    close(clientSocket);

    tcpServer.Stop();

    return 0;
}