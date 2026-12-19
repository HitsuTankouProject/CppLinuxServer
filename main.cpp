#include <iostream>
#include <cassert>
#include <fcntl.h>
#include <cerrno>

#include "Network/NetworkServer.h"
#include "Network/Socket/SocketUtility.h"

int main()
{
    int tcpSocket = -1;
    int udpSocket = -1;
    int extraSocket = -1;

    // 1. Initial State Test
    assert(!NetworkServer::IsRunning());

    std::cout << "Initial State Test Passed!\n";

    // 2. Create Socket Before Start Test
    assert(!NetworkServer::TryCreateTCPSocket(5000, tcpSocket));
    assert(!NetworkServer::TryCreateTCPSocket(5001, udpSocket));

    assert(tcpSocket == -1);
    assert(udpSocket == -1);

    std::cout << "Create Socket Before Start Test Passed!\n";

    // 3. Start Test
    assert(NetworkServer::Start());
    assert(NetworkServer::IsRunning());

    std::cout << "Start Test Passed!\n";

    // 4. Duplicate Start Test
    assert(!NetworkServer::Start());
    assert(NetworkServer::IsRunning());

    std::cout << "Duplicate Start Test Passed!\n";

    // 5. TCP Socket Creation Test
    assert(NetworkServer::TryCreateTCPSocket(5000, tcpSocket));
    assert(tcpSocket >= 0);
    assert(NetworkServer::HasSocket(tcpSocket));
    assert(SocketUtility::IsNonBlocking(tcpSocket));

    std::cout << "TCP Socket Creation Test Passed!\n";

    // 6. UDP Socket Creation Test
    assert(NetworkServer::TryCreateUDPSocket(5001, udpSocket));
    assert(udpSocket >= 0);
    assert(NetworkServer::HasSocket(udpSocket));
    assert(SocketUtility::IsNonBlocking(udpSocket));

    std::cout << "UDP Socket Creation Test Passed!\n";

    // 7. Duplicate Port Test
    assert(!NetworkServer::TryCreateTCPSocket(5000, extraSocket));
    assert(extraSocket == -1);

    assert(!NetworkServer::TryCreateUDPSocket(5001, extraSocket));
    assert(extraSocket == -1);

    std::cout << "Duplicate Port Test Passed!\n";

    // 8. Multiple Socket Creation Test
    assert(NetworkServer::TryCreateTCPSocket(5002, extraSocket));
    assert(NetworkServer::HasSocket(extraSocket));

    std::cout << "Multiple Socket Creation Test Passed!\n";

    // 9. Close Socket Test
    assert(NetworkServer::CloseSocket(tcpSocket));
    assert(!NetworkServer::HasSocket(tcpSocket));

    // Verify that the file descriptor is actually closed.
    assert(fcntl(tcpSocket, F_GETFD) == -1);
    assert(errno == EBADF);

    std::cout << "Close Socket Test Passed!\n";

    // 10. Duplicate Close Test
    assert(!NetworkServer::CloseSocket(tcpSocket));

    std::cout << "Duplicate Close Test Passed!\n";

    // 11. Invalid Socket Test
    assert(!NetworkServer::HasSocket(-1));
    assert(!NetworkServer::CloseSocket(-1));

    std::cout << "Invalid Socket Test Passed!\n";

    // 12. Stop Test
    NetworkServer::Stop();

    assert(!NetworkServer::IsRunning());
    assert(!NetworkServer::HasSocket(udpSocket));
    assert(!NetworkServer::HasSocket(extraSocket));

    assert(fcntl(udpSocket, F_GETFD) == -1);
    assert(errno == EBADF);

    assert(fcntl(extraSocket, F_GETFD) == -1);
    assert(errno == EBADF);

    std::cout << "Stop Test Passed!\n";

    // 13. Duplicate Stop Test
    NetworkServer::Stop();
    assert(!NetworkServer::IsRunning());

    std::cout << "Duplicate Stop Test Passed!\n";

    // 14. Restart Test
    assert(NetworkServer::Start());

    assert(NetworkServer::TryCreateTCPSocket(5000, tcpSocket));
    assert(NetworkServer::TryCreateUDPSocket(5001, udpSocket));

    NetworkServer::Stop();

    assert(!NetworkServer::IsRunning());

    std::cout << "Restart Test Passed!\n";

    std::cout << "--------------------------------\n";
    std::cout << "All Socket Management Tests Passed!\n";

    return 0;
}