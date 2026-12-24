#include <iostream>
#include <chrono>
#include <thread>

#include "Network/NetworkServer.h"

int main()
{
    if (!NetworkServer::Start())
    {
        std::cerr << "NetworkServer Start Failed!\n";
        return 1;
    }

    int tcpSocket = -1;
    int udpSocket = -1;

    if (!NetworkServer::TryCreateTCPSocket(5000, tcpSocket))
    {
        NetworkServer::Stop();
        return 1;
    }

    if (!NetworkServer::TryCreateUDPSocket(5001, udpSocket))
    {
        NetworkServer::Stop();
        return 1;
    }

    std::cout << "Network Server Started!\n";
    std::cout << "TCP Port: 5000\n";
    std::cout << "UDP Port: 5001\n";

    // Keep processing network events.
    while (NetworkServer::IsRunning())
    {
        NetworkServer::Update();

        std::this_thread::sleep_for(
            std::chrono::milliseconds(16));
    }

    NetworkServer::Stop();

    return 0;
}