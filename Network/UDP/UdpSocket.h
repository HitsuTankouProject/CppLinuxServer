#pragma once

#include <cstdint>
#include <cstddef>
#include <netinet/in.h>

class UdpSocket
{
public:
    explicit UdpSocket(std::uint16_t port);
    ~UdpSocket();

    UdpSocket(const UdpSocket&) = delete;
    UdpSocket& operator=(const UdpSocket&) = delete;

    bool Start();

    bool IsOpen() const;

    int GetSocket() const;

    bool TrySendTo(
        const sockaddr_in& targetAddress,
        const char* data,
        std::size_t dataSize
    );

    bool TryReceiveFrom(
        sockaddr_in& senderAddress,
        char* buffer,
        std::size_t bufferSize,
        std::size_t& receivedSize
    );

    void Stop();

private:
    int serverSocket = -1;

    std::uint16_t listenPort;
};