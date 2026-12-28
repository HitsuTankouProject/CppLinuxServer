#include "NetworkServer.h"

#include <sys/socket.h>
#include <sys/epoll.h>
#include <netinet/in.h>
#include <unistd.h>
#include <arpa/inet.h>

#include <cerrno>
#include <iostream>
#include <algorithm>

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


void NetworkServer::Update()
{
    // Check whether the network server is running.
    if (!isRunning || epollFD == -1) return;

    // Store the events returned by the epoll instance.
    epoll_event events[maxEvents];

    // Retrieve ready events without blocking the server loop.
    // it only get the result form the ready sovkets
    // int epoll_wait(
    // int epfd,                    // target epoll Instance(the watcher)
    // struct epoll_event* events,  // the storing list
    // int maxevents,               // max events can return in once
    // int timeout                  // need to wait? 
    // 0 = dont wait, -1 = keep wait untill event happening or disconnect
    // 1 - 100ms(min - max for the waiting time)
    // );
    // return the envents index
    // -1 = error
    const int eventCount = epoll_wait(epollFD, events, maxEvents, 0);

    // Check whether an error occurred.
    if (eventCount == -1)
    {
        if (errno == EINTR) return;

        // TODO: Handle epoll_wait errors.
        return;
    }

    // Process each ready event.
    for (int i = 0; i < eventCount; ++i)
    {
        const int socket = events[i].data.fd;
        const std::uint32_t eventFlags = events[i].events;

        // Find the socket in the socket container.
        auto iterator = sockets.find(socket);

        if (iterator == sockets.end()) continue;

        // Dispatch the event based on the socket type.
        switch (iterator->second.socketType)
        {
            case SocketType::TCPListener:
                HandleTCPListenerEvent(socket, eventFlags);
                break;

            case SocketType::TCPConnection:
                HandleTCPConnectionEvent(socket, eventFlags);
                break;

            case SocketType::UDP:
                HandleUDPEvent(socket, eventFlags);
                break;
        }

    }

    // Release unused UDP receive blocks.
    udpReceiveBlockPool.ReleaseUnusedBlocks();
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
    const int newSocket = ::socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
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

SocketIOResult NetworkServer::TrySendTCP(int socket, const char* data, std::size_t dataSize, std::size_t& sentBytes)
{
    sentBytes = 0;
    if (!isRunning) return SocketIOResult::Error;

    // Find the registered socket.
    // And check the data is that null or 0
    auto iterator = sockets.find(socket);
    if (iterator == sockets.end() 
    || data == nullptr || dataSize == 0 
    || iterator->second.socketType != SocketType::TCPConnection) return SocketIOResult::Error;

    while (true)
    {
        // Attempt to send data without generating SIGPIPE.

        //ssize_t send(
        // int sockfd,          // target send socket
        // const void* buf,     // send data
        // size_t len,          // data size
        // int flags            // the extra setting
        // );
        const ssize_t result = send(socket, data, dataSize, MSG_NOSIGNAL);

        // Return the number of bytes successfully sent.
        if (result > 0)
        {
            sentBytes = static_cast<std::size_t>(result);
            return SocketIOResult::Success;
        }

        // No progress was made.
        if (result == 0) return SocketIOResult::Error;

        // Retry if the system call was interrupted.
        // EINTR = the system has been cut by the signal
        if (errno == EINTR) continue;

        // The socket cannot accept more data at the moment.
        // EAGAIN = the cant send in this tick
        // EWOULDBLOCK = this sending will block the update
        if (errno == EAGAIN || errno == EWOULDBLOCK) return SocketIOResult::WouldBlock;

        // The TCP connection is no longer available.
        // EPIPE = the client was close
        // ECONNRESET = the connection has beed reseted
        // ENOTCONN = the socket was offline
        if (errno == EPIPE || errno == ECONNRESET || errno == ENOTCONN) return SocketIOResult::Disconnected;

        // Handle other send errors.
        return SocketIOResult::Error;
    }


}


SocketIOResult NetworkServer::TrySendTCPRemaining(int socket, const char* data, std::size_t dataSize, std::size_t& totalSentBytes)
{
    // Validate the data and the current send offset.
    if (data == nullptr || dataSize == 0 || totalSentBytes > dataSize) return SocketIOResult::Error;

    // Continue sending until all data has been sent
    // or the socket cannot accept more data.
    while (totalSentBytes < dataSize)
    {
        std::size_t sentBytes = 0;

        const SocketIOResult result = TrySendTCP( socket,data + totalSentBytes, dataSize - totalSentBytes, sentBytes);

        // Update the total number of bytes sent.
        totalSentBytes += sentBytes;

        // Stop when the socket cannot continue sending.
        if (result != SocketIOResult::Success)  return result;
    }

    // All data has been sent.
    return SocketIOResult::Success;
}

SocketIOResult NetworkServer::TrySendUDP(int socket, const sockaddr_in& destinationAddress, const char* data, std::size_t dataSize)
{
    // Check whether the network server is running.
    if (!isRunning) return SocketIOResult::Error;

    // Check whether the socket exists.
    auto iterator = sockets.find(socket);

    if (iterator == sockets.end()) return SocketIOResult::Error;

    // Check whether the socket is a UDP socket.
    if (iterator->second.socketType != SocketType::UDP) return SocketIOResult::Error;

    // Validate the destination address.
    if (destinationAddress.sin_family != AF_INET || destinationAddress.sin_port == 0) return SocketIOResult::Error;

    // Validate the data pointer.
    if (data == nullptr && dataSize != 0) return SocketIOResult::Error;

    // Check whether the data exceeds the UDP send size limit.
    if (dataSize > udpSendBufferSize) return SocketIOResult::Error;

    while (true)
    {
        // Send the complete UDP datagram to the destination address.
        const ssize_t result = sendto(socket, data, dataSize, 0, reinterpret_cast<const sockaddr*>(&destinationAddress), sizeof(destinationAddress));

        // Check whether the complete datagram was sent.
        if (result >= 0)
        {
            if (static_cast<std::size_t>(result) == dataSize) return SocketIOResult::Success;

            return SocketIOResult::Error;
        }

        // Retry if the system call was interrupted by a signal.
        if (errno == EINTR) continue;

        // The socket is temporarily unable to send data.
        if (errno == EAGAIN || errno == EWOULDBLOCK) return SocketIOResult::WouldBlock;


        return SocketIOResult::Error;
    }
}


// UDP doesnt need the Listener
bool NetworkServer::TryCreateUDPSocket(std::uint16_t port, int& socket)
{
    socket = -1;

    // Check whether the network server is running.
    if (!isRunning) return false;

    // Create an IPv4 UDP socket.
    // SOCK_DGRAM is repensent use the UDP 
    const int newSocket = ::socket(AF_INET, SOCK_DGRAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
    if (newSocket == -1) return false;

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

    // Create an independent UDP receive buffer.
    auto [receiveIterator, receiveInserted] = udpReceiveBuffers.try_emplace(newSocket);
    if (!receiveInserted)
    {
        CloseSocket(newSocket);
        return false;
    }


    // Output the file descriptor of the registered socket.
    socket = newSocket;

    return true;
}

void NetworkServer::HandleTCPListenerEvent(int socket, std::uint32_t events)
{
    // Check whether a new connection is ready to be accepted.
    if ((events & EPOLLIN) == 0) return;

      for (int i = 0; i < maxAcceptCount; ++i) {

        sockaddr_in clientAddress{};
        socklen_t addressLength = sizeof(clientAddress);

        // Accept a new TCP connection in non-blocking mode.
        // int accept4(
        // int sockfd,              // the TCPListener's FD (the socket)
        // struct sockaddr* addr,   // the client's address
        // socklen_t* addrlen,      // address's size
        // int flags                // new socket setting
        // SOCK_NONBLOCK => new socket will be non-block
        // SOCK_CLOEXEC => shut down the FD want the exec success
        // );        
        const int clientSocket = accept4(socket, reinterpret_cast<sockaddr*>(&clientAddress), &addressLength, SOCK_NONBLOCK | SOCK_CLOEXEC);

        // Handle accept errors.
        if (clientSocket == -1)
        {
            // disconnect from the signal
            if (errno == EINTR) continue;
            
            // EAGAIN = no connection acceptable
            // EWOULDBLOCK = need to wait
            if (errno == EAGAIN || errno == EWOULDBLOCK) break;

            // TODO: Handle other accept errors.
            break;
        }

        // Register the client socket in the socket container.
        const bool inserted = sockets.emplace(clientSocket,SocketObject{clientSocket, SocketType::TCPConnection} ).second;

        if (!inserted)
        {
            close(clientSocket);
            continue;
        }

        // Create a receive buffer for the TCP connection
        auto [receiveIterator, receiveInserted] = tcpReceiveBuffers.try_emplace(clientSocket);

        if (!receiveInserted)
        {
            CloseSocket(clientSocket);
            continue;
            }

        // Allocate the fixed-capacity receive buffer
        receiveIterator->second.blocks.emplace_back();


        // Register the client socket in the epoll interest list.
        if (!RegisterSocketEvent(clientSocket))
        {
            sockets.erase(clientSocket);
            close(clientSocket);
            continue;
        }
        // Create a send buffer for the new TCP connection.
        const bool bufferInserted = tcpSendBuffers.try_emplace(clientSocket).second;

        // Close the connection if the send buffer cannot be registered.
        if (!bufferInserted)
        {
            CloseSocket(clientSocket);
            continue;
        }

        std::cout << "TCP Client Connected: " << clientSocket << std::endl;
    }

}

// TCP recive requide the source / purpose IP, source / purpose Port
// the TCP behavior will make the receiver become a little bit cross
// like client sending a two 100 bytes
// it might be 100 : 100 / 200 / 60 : 80 : 60
// it is non fixed
void NetworkServer::HandleTCPConnectionEvent(int socket, std::uint32_t events)
{
    // Check whether the socket has a pending error.
    if ((events & EPOLLERR) != 0)
    {
        CloseSocket(socket);
        return;
    }

    // Process pending TCP data when the socket is writable.
    if ((events & EPOLLOUT) != 0)
    {
        const SocketIOResult result = FlushTCPSendBuffer(socket);

        switch (result)
        {
            case SocketIOResult::Success:

                // Disable EPOLLOUT when all pending data has been sent.
                if (!ModifySocketEvent(socket, EPOLLIN))
                {
                    CloseSocket(socket);
                    return;
                }

                break;

            case SocketIOResult::WouldBlock:
            case SocketIOResult::BudgetExhausted:

                // Keep EPOLLOUT enabled for the remaining data.
                break;

            case SocketIOResult::BufferFull:
            case SocketIOResult::Disconnected:
            case SocketIOResult::DatagramDiscarded:
            case SocketIOResult::Error:

                // Close the connection when transmission fails.
                CloseSocket(socket);
                return;
        }
    }

    // Check whether the socket is ready for reading or has hung up.
    if ((events & (EPOLLIN | EPOLLHUP)) == 0) return;

    // maxTCPReceiveCount = once recive can handle events
    for (int i = 0; i < maxTCPReceiveCount; i++)
    {

        std::size_t receivedBytes = 0;
        const SocketIOResult result = TryReceiveTCP(socket, receivedBytes);
        switch (result)
        {
            case SocketIOResult::Success:
                std::cout << "TCP Socket: " << socket << " | Received: " << receivedBytes << " Bytes" << std::endl;
                break;

            case SocketIOResult::BufferFull:
                return;

            case SocketIOResult::WouldBlock:
            case SocketIOResult::BudgetExhausted:
            case SocketIOResult::Disconnected:
            case SocketIOResult::DatagramDiscarded:
            case SocketIOResult::Error:
                CloseSocket(socket);
                return;
        }
    }
}

SocketIOResult NetworkServer::TryReceiveTCP(int socket, std::size_t& receivedBytes)
{
    receivedBytes = 0;

    if (!isRunning) return SocketIOResult::Error;

    auto iterator = tcpReceiveBuffers.find(socket);

    if (iterator == tcpReceiveBuffers.end()) return SocketIOResult::Error;

    TCPReceiveBuffer& receiveBuffer = iterator->second;

    if (receiveBuffer.blocks.empty()) return SocketIOResult::Error;

    bool blockAdded = false;

    // Allocate a new block when the last block is full
    if (receiveBuffer.blocks.back().writeIndex == tcpReceiveBlockSize)
    {
        if (receiveBuffer.blocks.size() >= maxTCPReceiveBlockCount) return SocketIOResult::BufferFull;

        receiveBuffer.blocks.emplace_back();

        blockAdded = true;
    }

    TCPReceiveBlock& receiveBlock = receiveBuffer.blocks.back();

    // Calculate the available space in the current block
    const std::size_t writableBytes = tcpReceiveBlockSize - receiveBlock.writeIndex;

    const std::size_t allowedReceiveBytes = std::min(writableBytes, tcpReceiveBufferSize);

    char* writePosition = receiveBlock.data.data() + receiveBlock.writeIndex;

    while (true)
    {
        const ssize_t result = recv(socket, writePosition, allowedReceiveBytes, 0);

        if (result > 0)
        {
            receivedBytes = static_cast<std::size_t>(result);

            receiveBlock.writeIndex += receivedBytes;

            receiveBuffer.usedBytes += receivedBytes;

            return SocketIOResult::Success;
        }

        if (result < 0 && errno == EINTR) continue;

        const int receiveError = errno;

        // Release the newly allocated block if no data was received
        if (blockAdded) receiveBuffer.blocks.pop_back();

        if (result == 0) return SocketIOResult::Disconnected;

        if (receiveError == EAGAIN || receiveError == EWOULDBLOCK) return SocketIOResult::WouldBlock;

        if (receiveError == ECONNRESET || receiveError == ENOTCONN) return SocketIOResult::Disconnected;

        return SocketIOResult::Error;
    }
}


std::size_t NetworkServer::GetTCPReadableBytes(int socket)
{
    auto iterator = tcpReceiveBuffers.find(socket);

    if (iterator == tcpReceiveBuffers.end())
        return 0;

    return iterator->second.usedBytes;
}

bool NetworkServer::TryPeekTCPData(int socket, std::size_t dataSize, std::vector<char>& temporaryBuffer, const char*& data)
{
    data = nullptr;

    auto iterator = tcpReceiveBuffers.find(socket);

    if (iterator == tcpReceiveBuffers.end()) return false;

    const TCPReceiveBuffer& receiveBuffer = iterator->second;

    if (dataSize == 0 || dataSize > receiveBuffer.usedBytes) return false;

    if (receiveBuffer.blocks.empty()) return false;

    const TCPReceiveBlock& firstBlock = receiveBuffer.blocks.front();

    const std::size_t firstBlockReadableBytes = firstBlock.writeIndex - firstBlock.readIndex;

    // Return the original data directly if it is contiguous
    if (dataSize <= firstBlockReadableBytes)
    {
        data = firstBlock.data.data() + firstBlock.readIndex;

        return true;
    }

    // Prepare temporary storage for cross-block data
    temporaryBuffer.resize(dataSize);

    std::size_t copiedBytes = 0;

    // Copy the required data from each block in FIFO order
    for (const TCPReceiveBlock& receiveBlock : receiveBuffer.blocks)
    {
        const std::size_t readableBytes = receiveBlock.writeIndex - receiveBlock.readIndex;

        const std::size_t remainingBytes = dataSize - copiedBytes;

        const std::size_t copySize = std::min(readableBytes, remainingBytes);

        std::memcpy(temporaryBuffer.data() + copiedBytes, receiveBlock.data.data() + receiveBlock.readIndex, copySize);

        copiedBytes += copySize;

        if (copiedBytes == dataSize)
        {
            data = temporaryBuffer.data();

            return true;
        }
    }

    return false;
}

bool NetworkServer::TryConsumeTCPData(int socket, std::size_t dataSize)
{
    auto iterator = tcpReceiveBuffers.find(socket);

    if (iterator == tcpReceiveBuffers.end())
        return false;

    TCPReceiveBuffer& receiveBuffer = iterator->second;

    if (dataSize == 0 || dataSize > receiveBuffer.usedBytes)
        return false;

    std::size_t remainingBytes = dataSize;

    // Consume data from each block in FIFO order
    while (remainingBytes > 0)
    {
        TCPReceiveBlock& receiveBlock =
            receiveBuffer.blocks.front();

        const std::size_t readableBytes =
            receiveBlock.writeIndex - receiveBlock.readIndex;

        const std::size_t consumeSize =
            std::min(readableBytes, remainingBytes);

        receiveBlock.readIndex += consumeSize;

        receiveBuffer.usedBytes -= consumeSize;

        remainingBytes -= consumeSize;

        // Check whether the current block is fully consumed
        if (receiveBlock.readIndex == receiveBlock.writeIndex)
        {
            if (receiveBuffer.blocks.size() > 1)
            {
                // Release the fully consumed block
                receiveBuffer.blocks.pop_front();
            }
            else
            {
                // Reset the last block for reuse
                receiveBlock.readIndex = 0;
                receiveBlock.writeIndex = 0;
            }
        }
    }

    return true;
}



// UDP recive didnt requide the FD
// so need to through the senderAddress's IP and Port
// to spec the clients
void NetworkServer::HandleUDPEvent(int socket, std::uint32_t events)
{
    // Check whether the socket is ready for reading.
    if ((events & EPOLLIN) == 0) return;

    for (int i = 0; i < maxUDPReceiveCount; i++)
    {

        std::size_t receivedBytes = 0;

        const SocketIOResult result = TryReceiveUDP(socket, receivedBytes);

        switch (result)
        {
        case SocketIOResult::Success:

            std::cout << "UDP Socket: " << socket << " | Received: " << receivedBytes<< " Bytes" << std::endl;
            TestUDPReceiveBuffer(socket);

            break;

        case SocketIOResult::DatagramDiscarded:
            std::cout << "UDP Datagram Discarded"<< std::endl;
            break;

        case SocketIOResult::BufferFull:
        case SocketIOResult::WouldBlock:
        case SocketIOResult::BudgetExhausted:
        case SocketIOResult::Disconnected:
        case SocketIOResult::Error:

            return;
        }

    }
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

    // Release the TCP send buffer if it exists.
    tcpSendBuffers.erase(socket);
    tcpReceiveBuffers.erase(socket);

    // Return UDP receive blocks to the shared pool.
    auto udpIterator = udpReceiveBuffers.find(socket);

    if (udpIterator != udpReceiveBuffers.end())
    {
        ReleaseUDPReceiveBuffer(udpIterator->second);

        udpReceiveBuffers.erase(udpIterator);
    }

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

    // Release all TCP send buffers.
    tcpSendBuffers.clear();
    tcpReceiveBuffers.clear();

    // Return all UDP receive blocks
    for (auto& [socket, receiveBuffer] : udpReceiveBuffers){ ReleaseUDPReceiveBuffer(receiveBuffer); }
    udpReceiveBuffers.clear();

    // Clear the shared UDP block pool
    if (!udpReceiveBlockPool.Clear())std::cerr << "UDP Block Pool Clear Failed"<< std::endl;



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
bool NetworkServer::ModifySocketEvent(int socket, std::uint32_t events)
{
    // Check whether the epoll instance is available.
    if (epollFD == -1) return false;

    // Check whether the socket is registered.
    if (!sockets.contains(socket)) return false;

    // Configure the new event settings.
    epoll_event event{};

    event.events = events;
    event.data.fd = socket;

    // Modify the socket's event settings.
    // EPOLL_CTL_MOD <= the mode will use in the socket(transfor)
    // EPOLL_CTL_MOD = cover the watcher event
    // EPOLL_CTL_ADD = add a new
    // EPOLL_CTL_DEL = remove it
    return epoll_ctl(epollFD, EPOLL_CTL_MOD, socket, &event) == 0;
}

// this is for give out the data control to the queue
// to prevent the data copy process
// sample : bool queued = NetworkServer::QueueTCPData(clientSocket,std::move(packetData));
// we will do twice of the std::move
// first => allow the function can give out the control
// second => give out the control to the quene from the function
// if we dont do the second move, the data will just copy 
bool NetworkServer::QueueTCPData(int socket, std::vector<char>&& data)
{
    // Check whether the network server is running.
    if (!isRunning) return false;

    // Check whether the data is empty.
    if (data.empty()) return false;

    // Find the send buffer of the TCP connection.
    auto iterator = tcpSendBuffers.find(socket);

    if (iterator == tcpSendBuffers.end()) return false;

    TCPSendBuffer& sendBuffer = iterator->second;

    // Store the data size before transferring ownership.
    const std::size_t dataSize = data.size();

    // Check whether the new data exceeds the pending data limit.
    if (dataSize > maxTCPPendingBytes - sendBuffer.pendingBytes) return false;

    // Check whether the send queue is currently empty.
    const bool wasEmpty = sendBuffer.pendingData.empty();

    // Create a new transmission buffer.
    sendBuffer.pendingData.emplace_back();

    // Enable EPOLLOUT when the first pending buffer is added.
    if (wasEmpty)
    {
        if (!ModifySocketEvent(socket, EPOLLIN | EPOLLOUT))
        {
            // Remove the empty buffer if event modification fails.
            sendBuffer.pendingData.pop_back();
            return false;
        }
    }

    // Transfer ownership of the data to the send queue.
    sendBuffer.pendingData.back().data = std::move(data);

    // Update the total number of pending bytes.
    sendBuffer.pendingBytes += dataSize;

    return true;
}

SocketIOResult NetworkServer::FlushTCPSendBuffer(int socket)
{
    // Find the send buffer of the TCP connection.
    auto iterator = tcpSendBuffers.find(socket);

    if (iterator == tcpSendBuffers.end()) return SocketIOResult::Error;

    TCPSendBuffer& sendBuffer = iterator->second;

    // Initialize the remaining transmission budget.
    std::size_t remainingBudget = maxTCPFlushBytes;

    // Process pending data in FIFO order.
    while (!sendBuffer.pendingData.empty())
    {
        // Stop if the transmission budget has been reached.
        if (remainingBudget == 0) return SocketIOResult::BudgetExhausted;

        // Get the first pending transmission buffer.
        TCPSendData& sendData = sendBuffer.pendingData.front();

        // Store the number of bytes sent before this operation.
        const std::size_t previousSentBytes = sendData.sentBytes;

        // Calculate the remaining data size.
        const std::size_t remainingDataSize = sendData.data.size() - sendData.sentBytes;
        // Limit the transmission size to the remaining budget.
        const std::size_t allowedSendBytes = std::min(remainingDataSize, remainingBudget);
        // Calculate the target send offset for this operation.
        const std::size_t targetSentBytes = sendData.sentBytes + allowedSendBytes;

        // Send the remaining bytes.
        const SocketIOResult result = TrySendTCPRemaining(
            socket,
            sendData.data.data(),
            targetSentBytes,
            sendData.sentBytes);

        // Calculate the number of newly sent bytes.
        const std::size_t newlySentBytes = sendData.sentBytes - previousSentBytes;

        // Update the total number of pending bytes.
        sendBuffer.pendingBytes -= newlySentBytes;
        remainingBudget -= newlySentBytes;

        // Stop if the transmission cannot continue.
        if (result != SocketIOResult::Success) return result;

        // Remove the buffer only when all its data has been sent.
        if (sendData.sentBytes == sendData.data.size()) sendBuffer.pendingData.pop_front();
    }

    return SocketIOResult::Success;
}

void NetworkServer::ReleaseUDPReceiveBuffer(UDPReceiveBuffer& receiveBuffer)
{
    // Return all blocks to the shared pool
    while (!receiveBuffer.blocks.empty())
    {
        udpReceiveBlockPool.ReturnBlock(std::move(receiveBuffer.blocks.front()));

        receiveBuffer.blocks.pop_front();
    }

    // Reset the unread datagram count
    receiveBuffer.usedDatagramCount = 0;
}

SocketIOResult NetworkServer::TryReceiveUDP(int socket, std::size_t& receivedBytes)
{
    receivedBytes = 0;

    if (!isRunning) return SocketIOResult::Error;

    auto iterator = udpReceiveBuffers.find(socket);

    if (iterator == udpReceiveBuffers.end()) return SocketIOResult::Error;

    UDPReceiveBuffer& receiveBuffer = iterator->second;

    bool blockAdded = false;

    // Check whether a writable block exists.
    if (receiveBuffer.blocks.empty() || receiveBuffer.blocks.back()->writeIndex == udpReceiveBlockSize)
    {
        std::unique_ptr<UDPReceiveBlock> newBlock;

        // Acquire a block if the socket capacity allows it.
        if (receiveBuffer.blocks.size() < maxUDPReceiveBlockCount)
            newBlock = udpReceiveBlockPool.AcquireBlock();

        if (newBlock)
            // Add a newly acquired block.
            receiveBuffer.blocks.emplace_back(std::move(newBlock));
        else
        {
            // Check the next datagram before dropping old data.
            ssize_t pendingBytes;

            while (true)
            {
                pendingBytes = recvfrom(socket, nullptr, 0, MSG_PEEK | MSG_TRUNC, nullptr, nullptr);
                if (pendingBytes < 0 && errno == EINTR)continue;
                break;
            }

            // Check whether a datagram is available.
            if (pendingBytes < 0)
            {
                if (errno == EAGAIN || errno == EWOULDBLOCK) 
                    return SocketIOResult::WouldBlock;

                return SocketIOResult::Error;
            }

            // Discard oversized datagrams.
            if (static_cast<std::size_t>(pendingBytes) > udpReceiveDatagramSize)
                return TryDiscardUDPData(socket);

            // Reuse the oldest block through the shared pool.
            if (!udpReceiveBlockPool.TryReuseOldestBlock(receiveBuffer))
                return TryDiscardUDPData(socket);
        }

        blockAdded = true;
    }

    UDPReceiveBlock& receiveBlock = *receiveBuffer.blocks.back();

    UDPReceiveData& receiveData = receiveBlock.datagrams[receiveBlock.writeIndex];

    while (true)
    {
        socklen_t addressLength = sizeof(receiveData.senderAddress);

        // Receive directly into the datagram slot.
        const ssize_t result = recvfrom(socket, receiveData.data.data(), receiveData.data.size(),
            MSG_TRUNC, reinterpret_cast<sockaddr*>(&receiveData.senderAddress), &addressLength);

        // Retry if interrupted by a signal.
        if (result < 0 && errno == EINTR) continue;

        // Commit a successfully received datagram.
        if (result >= 0 && static_cast<std::size_t>(result) <= receiveData.data.size())
        {
            receivedBytes = static_cast<std::size_t>(result);

            receiveData.socket = socket;
            receiveData.dataSize = receivedBytes;

            receiveBlock.writeIndex++;
            receiveBuffer.usedDatagramCount++;

            return SocketIOResult::Success;
        }

        const int receiveError = errno;

        // Return the unused block to the shared pool.
        if (blockAdded)
        {
            udpReceiveBlockPool.ReturnBlock(std::move(receiveBuffer.blocks.back()));
            receiveBuffer.blocks.pop_back();
        }

        // Discard oversized datagrams.
        if (result >= 0) return SocketIOResult::DatagramDiscarded;

        // No more datagrams are available.
        if (receiveError == EAGAIN || receiveError == EWOULDBLOCK)
            return SocketIOResult::WouldBlock;

        return SocketIOResult::Error;
    }
}

bool NetworkServer::TryPeekUDPData(int socket, const UDPReceiveData*& data)
{
    data = nullptr;

    auto iterator = udpReceiveBuffers.find(socket);

    if (iterator == udpReceiveBuffers.end())return false;

    const UDPReceiveBuffer& receiveBuffer = iterator->second;

    // Check whether a datagram is available.
    if (receiveBuffer.usedDatagramCount == 0 || receiveBuffer.blocks.empty()) return false;

    // Get the first receive block.
    const UDPReceiveBlock& receiveBlock = *receiveBuffer.blocks.front();

    // Return a pointer to the next unread datagram.
    data = &receiveBlock.datagrams[receiveBlock.readIndex];

    return true;
}

bool NetworkServer::TryConsumeUDPData(int socket)
{
    auto iterator = udpReceiveBuffers.find(socket);

    if (iterator == udpReceiveBuffers.end()) return false;

    UDPReceiveBuffer& receiveBuffer = iterator->second;

    // Check whether a datagram is available.
    if (receiveBuffer.usedDatagramCount == 0 || receiveBuffer.blocks.empty()) return false;

    UDPReceiveBlock& receiveBlock = *receiveBuffer.blocks.front();

    // Consume one datagram.
    receiveBlock.readIndex++;

    receiveBuffer.usedDatagramCount--;

    // Return the block when all datagrams are consumed.
    if (receiveBlock.readIndex == receiveBlock.writeIndex)
    {
        udpReceiveBlockPool.ReturnBlock(std::move(receiveBuffer.blocks.front()));
        receiveBuffer.blocks.pop_front();
    }

    return true;
}

std::size_t NetworkServer::GetUDPReadableDatagramCount(int socket)
{
    auto iterator = udpReceiveBuffers.find(socket);

    if (iterator == udpReceiveBuffers.end())return 0;
    return iterator->second.usedDatagramCount;
}

SocketIOResult NetworkServer::TryDiscardUDPData(int socket)
{
    if (!isRunning) return SocketIOResult::Error;

    if (udpReceiveBuffers.find(socket) == udpReceiveBuffers.end()) return SocketIOResult::Error;

    while (true)
    {
        // Remove one datagram without storing its payload.
        const ssize_t result = recvfrom(socket, nullptr, 0, MSG_TRUNC, nullptr, nullptr);

        if (result >= 0) return SocketIOResult::DatagramDiscarded;

        if (errno == EINTR) continue;

        if (errno == EAGAIN || errno == EWOULDBLOCK) return SocketIOResult::WouldBlock;

        return SocketIOResult::Error;
    }
}