#include "Network/UDP/UdpSocket.h"

#include <iostream>
#include <array>

int main()
{
    UdpSocket udpSocket(5001);

    if (!udpSocket.Start()) return 1;

    constexpr std::size_t bufferSize = 1200;

    std::array<char, bufferSize> buffer{};

    sockaddr_in senderAddress{};
    std::size_t receivedSize = 0;

    while (true)
    {
        if (!udpSocket.TryReceiveFrom(
            senderAddress,
            buffer.data(),
            buffer.size(),
            receivedSize))
        {
            std::cerr << "UDP Receive Failed\n";
            continue;
        }

        std::cout << "Received " << receivedSize << " bytes: ";

        std::cout.write(buffer.data(), receivedSize);
        std::cout << '\n';

        if (!udpSocket.TrySendTo(
            senderAddress,
            buffer.data(),
            receivedSize))
        {
            std::cerr << "UDP Send Failed\n";
            continue;
        }

        std::cout << "UDP Send Successful\n";
    }

    return 0;
}