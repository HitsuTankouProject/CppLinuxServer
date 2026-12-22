#include "NetworkServer.h"
#include "Socket/SocketUtility.h"

#include <sys/socket.h>
#include <sys/epoll.h>
#include <netinet/in.h>
#include <unistd.h>
#include <cerrno>
// this is for the calling at the server start

bool NetworkServer::Start()
{
    // Prevent the network server from starting multiple times.
    if (isRunning) return false;

    // Create an epoll instance.
    epollFD = epoll_create1(EPOLL_CLOEXEC);

    // Check whether the epoll instance was created successfully.
    if (epollFD == -1) return false;

    // Mark the network server as running.
    isRunning = true;

    return true;
}

bool NetworkServer::IsRunning()
{
    return isRunning;
}

// it only find is that the linking is inside the dictaray
// it wont konw is that still linking or not
bool NetworkServer::HasSocket(int socket)
{
    // Check whether the socket exists in the socket container.
    return sockets.contains(socket);
}

bool NetworkServer::TryCreateTCPSocket(std::uint16_t port, int& socket)
{
    socket = -1;

    // Check whether the network server is running.
    if (!isRunning) return false;

    // Create an IPv4 TCP socket.
    // AF_INET is represent using the IPv4
    // I am using my pc, as a result I dont need to using the 128bits IPv6
    // SOCK_STREAM is represent the TCP connecting formale
    const int newSocket = ::socket(AF_INET, SOCK_STREAM, 0);

    if (newSocket == -1) return false;

    // Allow the reuse of the local address.
    const int reuseAddress = 1;

    // Set Socket Option
    // SOL_SOCKET = the socket is stay in which level (the netWork setting)
    // SO_REUSEADDR = the opction name of the switch, 
    // SO_REUSEADDR will allow that when the server shut down and on it will target the same port
    // wont return Error -- [ Address already in use ]
    if (setsockopt(newSocket, SOL_SOCKET, SO_REUSEADDR, &reuseAddress, sizeof(reuseAddress)) == -1)
    {
        // the socket will requite the Linux foe the socket
        // close(target socket) will shut down the socket's file Descriptor
        // close wont change the socket, it just close the file
        close(newSocket);
        return false;
    }

    // Enable non-blocking mode.
    // which means that this transfor wont be block and wont wait it
    // the process will still go on
    if (!SocketUtility::SetNonBlocking(newSocket, true))
    {
        // if error will close the socket
        close(newSocket);
        return false;
    }

    // Configure the local address.
    sockaddr_in serverAddress{};
    
    // using which connection
    serverAddress.sin_family = AF_INET;
    // store the Port Number
    //htons = Host TO Network Short。
    //the port will turn to Big-endian(the network byte order)
    serverAddress.sin_port = htons(port);
    //htons = Host TO Network LONG。
    // this is setting the IPv4 Address
    // if I have the target address can use
    // if (inet_pton(AF_INET, "IPv4 Address", &serverAddress.sin_addr) != 1)
    // {
    //  it checking the IPv4 address formale is correct or not
    //  close(newSocket);
    //  return false;
    // }
    // INADDR_ANY = any correct IPv4 address
    serverAddress.sin_addr.s_addr = htonl(INADDR_ANY);

    // Bind the socket to the local address.
    // linking the port number and the Ip address to the socket
    if (bind(newSocket, reinterpret_cast<const sockaddr*>(&serverAddress), sizeof(serverAddress)) == -1)
    {
        close(newSocket);
        return false;
    }

    // it will try to setting the socket to the Listening Socket
    // and setting thr limit of the this socket listen line (waiting volume)
    // if already have the line then update the Queue volume of the line 
    // wont update the inside data
    if (listen(newSocket, listenBacklog) == -1)
    {
        // if there is a wrong socket or cant support to the listen
        close(newSocket);
        return false;
    }

    // Register the socket in the socket container.
    // std::pair<iterator, bool> emplace(Args&&... args); 
    // this is inside the C++ Standard Library
    // iterator => .first + .second will repensent the newSocket and the SocketObject
    // inserted => is that added success or not   
    auto [iterator, inserted] = sockets.emplace(newSocket, SocketObject{newSocket, SocketType::TCPListener});


    if (!inserted)
    {
        close(newSocket);
        return false;
    }

    // Register the socket in the epoll interest list.
    if (!RegisterSocketEvent(newSocket))
    {
        // Remove the socket from the socket container.
        sockets.erase(newSocket);

        // Close the socket and release its file descriptor.
        close(newSocket);

        return false;
    }
    // Return the file descriptor of the registered socket.
    socket = newSocket;

    return true;
}

// UDP doesnt need the Listener
bool NetworkServer::TryCreateUDPSocket(std::uint16_t port, int& socket)
{
    socket = -1;

    // Check whether the network server is running.
    if (!isRunning) return false;

    // Create an IPv4 UDP socket.
    // SOCK_DGRAM is repensent use the UDP 
    const int newSocket = ::socket(AF_INET, SOCK_DGRAM, 0);

    if (newSocket == -1) return false;

    // Enable non-blocking mode.
    if (!SocketUtility::SetNonBlocking(newSocket, true))
    {
        close(newSocket);
        return false;
    }

    // Configure the local address.
    sockaddr_in serverAddress{};
    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(port);
    serverAddress.sin_addr.s_addr = htonl(INADDR_ANY);

    // Bind the socket to the local address.
    if (bind(newSocket, reinterpret_cast<const sockaddr*>(&serverAddress), sizeof(serverAddress)) == -1)
    {
        close(newSocket);
        return false;
    }

    // Register the socket in the socket container.
    const bool inserted = sockets.emplace(newSocket, SocketObject{newSocket, SocketType::UDP}).second;

    if (!inserted)
    {
        close(newSocket);
        return false;
    }

    // Register the socket in the epoll interest list.
    if (!RegisterSocketEvent(newSocket))
    {
        sockets.erase(newSocket);
        close(newSocket);
        return false;
    }
    // Output the file descriptor of the registered socket.
    socket = newSocket;

    return true;
}

bool NetworkServer::CloseSocket(int socket)
{
    // Find the registered socket.
    auto iterator = sockets.find(socket);

    // Check whether the socket is registered.
    // which means it cant find the socket
    if (iterator == sockets.end()) return false;

    // Remove the socket from the epoll interest list.
    const bool unregistered = UnregisterSocketEvent(socket);

    // Close the socket and release its file descriptor.
    const bool closed = close(socket) == 0;

    // Remove the socket from the socket container.
    sockets.erase(iterator);

    // Return whether the socket was closed successfully.
    return unregistered && closed;
}

void NetworkServer::Stop()
{
    if (!isRunning) return;

    // Close all registered sockets.
    for (const auto& [socket, socketObject] : sockets)
    {
        close(socket);
    }

    // Remove all registered socket information.
    sockets.clear();
    // Close the epoll instance.
    if (epollFD != -1)
    {
        close(epollFD);
        epollFD = -1;
    }
    // Mark the network server as stopped.
    isRunning = false;

}

// Register the socket event that we want

bool NetworkServer::RegisterSocketEvent(int socket)
{
    // Check whether the epoll instance is available.
    if (epollFD == -1) return false;

    // Configure the event to monitor.
    epoll_event event{};

    // Monitor read-ready events.
    // events = the type of the event we want
    // EPOLLIN = Read Readiness
    // TCPListener = waiting the accept
    // TCPConnection = can read the data / detected the EOF
    // UDP = can recive the Datagram
    event.events = EPOLLIN;

    // Store the file descriptor of the monitored socket.
    // data = the data return went the event happening 
    event.data.fd = socket;

    // Register the socket in the epoll interest list.
    //int epoll_ctl(
    // int epfd,                    // which epoll Instance we want to use
    // int op,                      // doing what process
    // EPOLL_CTL_ADD = add new event we want to watch
    // EPOLL_CTL_DEL = remove the target
    // EPOLL_CTL_MOD = change the watching setting
    // int fd,                      // the socket we want to watch
    // struct epoll_event* event    // watching event
    // );
    // 0 = success , -1 = fail
    // if the watching list have the socket will retuen -1 as well
    return epoll_ctl(epollFD, EPOLL_CTL_ADD, socket, &event) == 0;
}

// it just stop to watching wont stop the socket
bool NetworkServer::UnregisterSocketEvent(int socket)
{
    // Check whether the epoll instance is available.
    if (epollFD == -1) return false;

    // Remove the socket from the epoll interest list.
    // we dont need a event type went remove from the list
    return epoll_ctl(epollFD, EPOLL_CTL_DEL, socket, nullptr) == 0;
}