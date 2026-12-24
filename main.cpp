#include <iostream>
#include <csignal>

#include "Network/NetworkServer.h"
#include "ServerCore/ServerLoop.h"
#include "ServerCore/ServerTime.h"

volatile std::sig_atomic_t shutdownRequested = 0;

void HandleShutdownSignal(int)
{
    shutdownRequested = 1;
}

int main()
{
    // Register shutdown signals.
    std::signal(SIGINT, HandleShutdownSignal);
    std::signal(SIGTERM, HandleShutdownSignal);

    // Start the network server.
    if (!NetworkServer::Start())
    {
        std::cerr << "NetworkServer Start Failed!\n";
        return 1;
    }

    int tcpSocket = -1;
    int udpSocket = -1;

    // Create the TCP listener socket.
    if (!NetworkServer::TryCreateTCPSocket(5000, tcpSocket))
    {
        NetworkServer::Stop();
        return 1;
    }

    // Create the UDP socket.
    if (!NetworkServer::TryCreateUDPSocket(5001, udpSocket))
    {
        NetworkServer::Stop();
        return 1;
    }

    // Configure the server tick rate.
    ServerLoop::SetTickRate(60);

    std::cout << "Network Server Started!\n";
    std::cout << "TCP Port: 5000\n";
    std::cout << "UDP Port: 5001\n";

    // Run the server update loop.
    ServerLoop::Run([]()
    {
        if (shutdownRequested != 0)
        {
            ServerLoop::Stop();
            return;
        }

        NetworkServer::Update();
    });

    // Release all network resources.
    NetworkServer::Stop();

    std::cout << "Server Stopped Successfully!\n";

    std::cout << "Total Server Time: "
              << ServerTime::GetServerTime()
              << " Seconds\n";

    std::cout << "Total Tick Count: "
              << ServerTime::GetTickCount()
              << '\n';

    return 0;
}