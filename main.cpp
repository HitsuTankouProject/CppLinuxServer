#include "Network/UdpSocket.h"

int main()
{
    UdpSocket udpSocket(5001);

    if (!udpSocket.Start())
    {
        return 1;
    }

    udpSocket.Run();

    return 0;
}