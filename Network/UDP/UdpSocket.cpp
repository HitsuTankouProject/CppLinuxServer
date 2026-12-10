#include "UdpSocket.h"

#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

#include <array>
#include <iostream>

UdpSocket::UdpSocket(std::uint16_t port)
    : listenPort(port)
{
}

UdpSocket::~UdpSocket()
{
    Stop();
}

bool UdpSocket::Start()
{
    serverSocket = socket(AF_INET, SOCK_DGRAM, 0);

    if (serverSocket < 0)
    {
        std::cerr << "Failed to create UDP socket\n";
        return false;
    }

    sockaddr_in serverAddress{};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(listenPort);
    serverAddress.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(
        serverSocket,
        reinterpret_cast<sockaddr*>(&serverAddress),
        sizeof(serverAddress)) < 0)
    {
        std::cerr << "Failed to bind UDP socket\n";
        Stop();
        return false;
    }

    isRunning = true;

    std::cout << "UDP Server started on port "
              << listenPort << '\n';

    return true;
}

void UdpSocket::Run()
{
    std::array<char, 1024> buffer{};

    while (isRunning)
    {
        sockaddr_in clientAddress{};
        socklen_t clientAddressSize = sizeof(clientAddress);

        ssize_t receivedBytes = recvfrom(
            serverSocket,
            buffer.data(),
            buffer.size(),
            0,
            reinterpret_cast<sockaddr*>(&clientAddress),
            &clientAddressSize
        );

        if (receivedBytes < 0)
        {
            if (isRunning)
            {
                std::cerr << "UDP receive failed\n";
            }
            break;
        }

        std::cout << "Received "
                  << receivedBytes
                  << " bytes\n";

        const char response[] = "Hello Client";

        sendto(
            serverSocket,
            response,
            sizeof(response) - 1,
            0,
            reinterpret_cast<sockaddr*>(&clientAddress),
            clientAddressSize
        );
    }
}

void UdpSocket::Stop()
{
    isRunning = false;

    if (serverSocket >= 0)
    {
        close(serverSocket);
        serverSocket = -1;
    }
}