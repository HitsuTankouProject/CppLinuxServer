#include "Network/UDP/UdpSocket.h"

#include <arpa/inet.h>
#include <iostream>

int main()
{
    UdpSocket udpSocket(5001);

    if (!udpSocket.Start()) return 1;

    sockaddr_in targetAddress{};

    targetAddress.sin_family = AF_INET;
    targetAddress.sin_port = htons(5002);

    if (inet_pton(AF_INET, "127.0.0.1",
        &targetAddress.sin_addr) != 1)
        return 1;

    const char message[] = "Hello UDP Client";

    if (!udpSocket.TrySendTo(
        targetAddress,
        message,
        sizeof(message) - 1))
    {
        std::cerr << "UDP Send Failed\n";
        return 1;
    }

    std::cout << "UDP Send Successful\n";

    return 0;
}