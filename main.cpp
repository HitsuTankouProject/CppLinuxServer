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
    int udpSocket = -1;

    // Create the TCP listening socket.
    if (!NetworkServer::TryCreateTCPSocket(5000, tcpSocket))
    {
        std::cerr << "TCP Socket Creation Failed!" << std::endl;
        NetworkServer::Stop();
        return 1;
    }

    // Create the UDP socket.
    if (!NetworkServer::TryCreateUDPSocket(5001, udpSocket))
    {
        std::cerr << "UDP Socket Creation Failed!" << std::endl;
        NetworkServer::Stop();
        return 1;
    }

    std::cout << "--------------------------------" << std::endl;
    std::cout << "TCP / UDP Event Management Test" << std::endl;
    std::cout << "TCP Port: 5000" << std::endl;
    std::cout << "TCP Socket: " << tcpSocket << std::endl;
    std::cout << "UDP Port: 5001" << std::endl;
    std::cout << "UDP Socket: " << udpSocket << std::endl;
    std::cout << "--------------------------------" << std::endl;

    // Process TCP and UDP events continuously.
    while (NetworkServer::IsRunning())
    {
        NetworkServer::Update();

        std::this_thread::sleep_for(
            std::chrono::milliseconds(16)
        );
    }

    NetworkServer::Stop();

    return 0;
}