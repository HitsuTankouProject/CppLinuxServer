#include <iostream>
#include <cassert>
#include <fcntl.h>
#include <sys/socket.h>
#include <unistd.h>

#include "Network/Socket/SocketUtility.h"

void TestSocketMode(int socketType)
{
    const int socket = ::socket(AF_INET, socketType, 0);

    assert(socket != -1);

    // 1. Check the default socket mode.
    assert(!SocketUtility::IsNonBlocking(socket));

    // 2. Enable non-blocking mode.
    assert(SocketUtility::SetNonBlocking(socket, true));
    assert(SocketUtility::IsNonBlocking(socket));

    // 3. Enable non-blocking mode again.
    assert(SocketUtility::SetNonBlocking(socket, true));
    assert(SocketUtility::IsNonBlocking(socket));

    // 4. Disable non-blocking mode.
    assert(SocketUtility::SetNonBlocking(socket, false));
    assert(!SocketUtility::IsNonBlocking(socket));

    // 5. Disable non-blocking mode again.
    assert(SocketUtility::SetNonBlocking(socket, false));
    assert(!SocketUtility::IsNonBlocking(socket));

    // 6. Check whether other flags are preserved.
    const int originalFlags = fcntl(socket, F_GETFL);
    assert(originalFlags != -1);

    assert(SocketUtility::SetNonBlocking(socket, true));

    const int enabledFlags = fcntl(socket, F_GETFL);
    assert(enabledFlags != -1);
    assert(enabledFlags == (originalFlags | O_NONBLOCK));

    assert(SocketUtility::SetNonBlocking(socket, false));

    const int restoredFlags = fcntl(socket, F_GETFL);
    assert(restoredFlags == originalFlags);

    // 7. Close the socket.
    close(socket);
}

int main()
{
    // TCP socket test.
    TestSocketMode(SOCK_STREAM);
    std::cout << "TCP Socket Mode Test Passed!\n";

    // UDP socket test.
    TestSocketMode(SOCK_DGRAM);
    std::cout << "UDP Socket Mode Test Passed!\n";

    // Invalid socket test.
    assert(!SocketUtility::SetNonBlocking(-1, true));
    assert(!SocketUtility::SetNonBlocking(-1, false));
    assert(!SocketUtility::IsNonBlocking(-1));

    std::cout << "Invalid Socket Test Passed!\n";

    std::cout << "--------------------------------\n";
    std::cout << "All SocketUtility Tests Passed!\n";

    return 0;
}