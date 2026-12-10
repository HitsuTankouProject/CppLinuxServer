#include "Network/TCP/TcpServer.h"
#include "Network/TCP/TcpConnection.h"

#include <iostream>

int main()
{
    TcpServer tcpServer(5000);

    if (!tcpServer.Start()) return 1;

    sockaddr_in clientAddress{};

    const int clientSocket = tcpServer.AcceptClient(clientAddress);

    if (clientSocket < 0) return 1;

    TcpConnection connection(clientSocket, clientAddress);

    std::cout << "Client connected\n";

    constexpr std::size_t bufferSize = 12;
    char buffer[bufferSize]{};

    if (!connection.TryReceiveExact(buffer, bufferSize))
        return 1;

    std::cout << "Received: ";
    std::cout.write(buffer, bufferSize);
    std::cout << '\n';

    if (!connection.TrySendAll(buffer, bufferSize))
        return 1;

    return 0;
}