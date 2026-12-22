#include <iostream>
#include <chrono>
#include <thread>

#include "Network/NetworkServer.h"

int main()
{
    // Initialize the network server.
    if (!NetworkServer::Start())
    {
        std::cerr << "NetworkServer Start Failed!" << std::endl;
        return 1;
    }

    int tcpSocket = -1;

    // Create and register a TCP listening socket.
    if (!NetworkServer::TryCreateTCPSocket(5000, tcpSocket))
    {
        std::cerr << "TCP Socket Creation Failed!" << std::endl;

        NetworkServer::Stop();
        return 1;
    }

    // Display server information.
    std::cout << "--------------------------------" << std::endl;
    std::cout << "TCP Event Management Test" << std::endl;
    std::cout << "TCP Server Started!" << std::endl;
    std::cout << "Listening Port: 5000" << std::endl;
    std::cout << "Listening Socket: " << tcpSocket << std::endl;
    std::cout << "--------------------------------" << std::endl;

    // Process network events continuously.
    while (NetworkServer::IsRunning())
    {
        NetworkServer::Update();

        // Prevent excessive CPU usage during testing.
        std::this_thread::sleep_for(
            std::chrono::milliseconds(16)
        );
    }

    // Release all network resources.
    NetworkServer::Stop();

    return 0;
}