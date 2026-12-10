#include "TcpServer.h"

#include <sys/socket.h>
#include <unistd.h>
#include <cerrno>
#include <iostream>

TcpServer::TcpServer(std::uint16_t port) : listenPort(port)
{

}

TcpServer::~TcpServer()
{
    Stop();
}


bool TcpServer::Start()
{
    // Prevent creating another listening socket.
    if (serverSocket >= 0) return false;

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
    serverSocket = socket(AF_INET, SOCK_STREAM, 0);

    if (serverSocket < 0)
    {
        std::cerr << "Failed to create TCP socket\n";
        return false;
    }

    // Allow the server to reuse the local address.
    const int reuseAddress = 1;

    // int setsockopt(
    // int sockfd,          // Which socket to configure
    // int level,           // Which level of socket options to access
    //                      // SOL_SOCKET  : Common socket options
    // int optname,         // Which option to configure ()
                            // SO_REUSEADDR => Allow reuse of the local address and port
                            // having a table (TCP Options)
    // const void* optval,  // Address of the option value(pointer)
    // socklen_t optlen     // Size of the option value in bytes(int = 4 bytes, pointer = 8 bytes)
    // );

    if (setsockopt( serverSocket, SOL_SOCKET, SO_REUSEADDR,
        &reuseAddress, sizeof(reuseAddress)) < 0)
    {
        Stop();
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
        std::cerr << "Failed to bind TCP socket\n";

        Stop();
        return false;
    }

    // int listen(
    // int sockfd,  // Which socket to listen on.
    // int backlog  // Maximum queue length for pending connections.
    //              // more like the line of waiting to run the acception
    //              // if the queue was full, the client may(not 100% do it) try to accept when the queue have space
    // );    
    if (listen(serverSocket, maxPendingConnections) < 0)
    {
        std::cerr << "Failed to listen on TCP socket\n";

        Stop();
        return false;
    }

    std::cout << "TCP Server started on port "
              << listenPort << '\n';

    return true;
}

// it's only accept 1 client each calling
// no auto close the Client Socket(need to close in others method)
// for get the connection
int TcpServer::AcceptClient(sockaddr_in& clientAddress)
{
    if (serverSocket < 0) return -1;

    while (true)
    {

        socklen_t clientAddressSize = sizeof(clientAddress);

        // int accept(
        // int sockfd,              // the Listening Socket
        // struct sockaddr* addr,   // Storing the Client's IP Address and Port Number
        // socklen_t* addrlen       // Address Structure's size Pointer
        //);

        const int clientSocket = accept( serverSocket, reinterpret_cast<sockaddr*>(&clientAddress), &clientAddressSize);

        // Return the new connected socket on success.
        if (clientSocket >= 0) return clientSocket;

        // retry it when the Single was stop 
        if (errno == EINTR) continue;

        // if any others error reason
        return -1;
    }
}

// for Closing the Listening Socket
void TcpServer::Stop()
{
    if (serverSocket >= 0)
    {
        close(serverSocket);

        serverSocket = -1;
    }
}