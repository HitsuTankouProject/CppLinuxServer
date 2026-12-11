#include "UdpSocket.h"

#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

#include <array>
#include <iostream>
#include <cerrno>

UdpSocket::UdpSocket(std::uint16_t port)
    : listenPort(port)
{
}

UdpSocket::~UdpSocket()
{
    Stop();
}

bool UdpSocket::Start()
{
    // Prevent creating another UDP socket.
    if (IsOpen()) return false;

    // int socket(
    // int domain,      // Which address family to use.
    //                  // AF_INET(IPv4), AF_INET6(IPv6)
    // int type,        // The type of socket communication.
    //                  // SOCK_STREAM => Byte Stream(usally in TCP)
    //                  // SOCK_DGRAM => Datagram(usally in UDP)
    // int protocol     // Which protocol to use.
    //                  // 0 => Use the default protocol
    //                  // based on domain and type.
    // );
    serverSocket = socket(AF_INET, SOCK_DGRAM, 0);

    if (serverSocket < 0)
    {
        std::cerr << "Failed to create UDP socket\n";
        return false;
    }

    //sockaddr_in => IPv4 Socket Address Structure(Linux)
    //struct sockaddr_in
    //{
    // sa_family_t    sin_family; 2 bytes
    // using which Address Family
    // AF_INET(IPv4), AF_INET6(IPv6), AF_UNIX(In this PC only)
    
    // in_port_t      sin_port; Big Endian(Network Byte Order) 2 bytes
    // usually 22(SSH), 80(HTTP), 443(HTTPS), 3306(MySQL)
    // Host → Network: htons()=>16bit, htonl()=>32bit
    // Network → Host: ntohs()=>16bit, ntohl()=>32bit

    // struct in_addr sin_addr; 32bit = 4 bytes
    // Specifies the IPv4 address, IPv4 Address is 32bit


    // unsigned char  sin_zero[8];
    // just a 	Padding Bytes for make sure the data is 16 bytes
    //};

    sockaddr_in serverAddress{};

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(listenPort);
    serverAddress.sin_addr.s_addr = htonl(INADDR_ANY);

    // link the Socket to Ip-Address and Port Number
    // int bind(
    //     int sockfd,          // Which socket to bind.
    //     const sockaddr* addr,// Pointer to the socket address structure.
    //     socklen_t addrlen    // Size of the address structure in bytes.
    //                          // use to be 16 bytes
    // );
    if (bind( serverSocket, reinterpret_cast<sockaddr*>(&serverAddress), sizeof(serverAddress)) < 0)
    {
        std::cerr << "Failed to bind UDP socket\n";

        Stop();
        return false;
    }

    std::cout << "UDP Socket started on port " << listenPort << '\n';

    return true;
}

bool UdpSocket::IsOpen() const
{
    return serverSocket >= 0;
}

int UdpSocket::GetSocket() const
{
    return serverSocket;
}

void UdpSocket::Stop()
{
    if (serverSocket >= 0)
    {
        close(serverSocket);

        serverSocket = -1;
    }
}

bool UdpSocket::TrySendTo(const sockaddr_in& targetAddress, const char* data, std::size_t dataSize)
{
    if (!IsOpen()) return false;

    while (true)
    {

        // ssize_t sendto(
        // int sockfd,                          // using which socket
        // const void* buf,                     // data(using the address(pointer))
        // size_t len,                          // dataSize
        // int flags,                           // need the extra setting in the sending
        //                                      // 0 = default
        // const struct sockaddr* dest_addr,    // target address and port
        // socklen_t addrlen                    // Address Structur's size
        // );
        const ssize_t sentBytes = sendto(
            serverSocket,
            data,
            dataSize,
            0,
            reinterpret_cast<const sockaddr*>(&targetAddress),
            sizeof(targetAddress)
        );

        if (sentBytes < 0)
        {
            // EINTR = stopping at the moment before the sendind 
            if (errno == EINTR) continue;

            return false;
        }

        return static_cast<std::size_t>(sentBytes) == dataSize;
    }
}

bool UdpSocket::TryReceiveFrom( sockaddr_in& senderAddress, char* buffer, std::size_t bufferSize, std::size_t& receivedSize)
{
    receivedSize = 0;
    senderAddress = {};

    if (!IsOpen()) return false;

    while (true)
    {
        socklen_t senderAddressSize = sizeof(senderAddress);

        // Receive Data from the socket
        // ssize_t recvfrom(
        // int sockfd,                  // using Socket
        // void* buf,                   // the buffer of the data store
        // size_t len,                  // the buffer's size(max can store)(bytes)
        // int flags,                   // any extra setting of this Receive
        //                              // 0(default), MSG_TRUNC(the actual datagram size)
        // struct sockaddr* src_addr,   // the ip-address and port number of the sender
        // socklen_t* addrlen           // the src_addr's size
        // );
        const ssize_t receivedBytes = recvfrom(
            serverSocket,
            buffer,
            bufferSize,
            MSG_TRUNC,
            reinterpret_cast<sockaddr*>(&senderAddress),
            &senderAddressSize
        );

        if (receivedBytes < 0)
        {
            // Retry if interrupted by a signal.
            if (errno == EINTR) continue;

            return false;
        }

        // Reject datagrams larger than the receive buffer.
        // the receivedBytes's size should less then or same the bufferSize
        // if over it means data lost(buffer's size not enought to carely the data (truncated))
        if (static_cast<std::size_t>(receivedBytes) > bufferSize)
            return false;

        receivedSize = static_cast<std::size_t>(receivedBytes);

        return true;
    }
}