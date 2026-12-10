#pragma once

#include <cstdint>

class UdpSocket
{
public:
    explicit UdpSocket(std::uint16_t port);
    ~UdpSocket();

    bool Start();
    // it shoukd spec send and recive
    
    void Run();
    void Stop();

private:
    int serverSocket = -1;
    std::uint16_t listenPort;
    bool isRunning = false;
};