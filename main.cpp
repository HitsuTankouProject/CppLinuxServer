#include "Network/TcpServer.h"
#include "Network/TcpSocketIO.h"

#include <iostream>
#include <unistd.h>

int main()
{
    TcpServer tcpServer(5000);

    if (!tcpServer.Start()) return 1;

    sockaddr_in clientAddress{};

    const int clientSocket = tcpServer.AcceptClient(clientAddress);

    if (clientSocket < 0) return 1;

    std::cout << "Client connected\n";

    constexpr std::size_t bufferSize = 12;
    char buffer[bufferSize]{};

    if (!TcpSocketIO::TryReceiveExact(
        clientSocket, buffer, bufferSize))
    {
        close(clientSocket);
        return 1;
    }

    std::cout << "Received: ";
    std::cout.write(buffer, bufferSize);
    std::cout << '\n';

    if (!TcpSocketIO::TrySendAll(
        clientSocket, buffer, bufferSize))
    {
        close(clientSocket);
        return 1;
    }

    close(clientSocket);
    tcpServer.Stop();

    return 0;
}