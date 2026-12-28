#pragma once

#include "Buffer/UDPReceiveBlockPool.h"



#include <netinet/in.h>
#include <array>
#include <deque>
#include <cstring>
#include <cstdint>
#include <cstddef>
#include <memory>
#include <vector>
#include <unordered_map>
#include <utility>



enum class SocketIOResult : std::uint8_t
{
    Success = 0,        //  data transfor success
    WouldBlock,         //  cant recive
    Disconnected,       //  client disconnected
    BudgetExhausted,     //  unexpected socket error occurred.
    Error,               //  others reason that it cant be success
    BufferFull,
    DatagramDiscarded
};

// Store an individual TCP transmission buffer.
struct TCPSendData
{
    std::vector<char> data;
    std::size_t sentBytes = 0;
};

// Manage pending TCP data in FIFO order.
struct TCPSendBuffer
{
    std::deque<TCPSendData> pendingData;
    std::size_t pendingBytes = 0;
};

inline constexpr std::size_t tcpReceiveBlockSize = 32 * 1024;

struct TCPReceiveBlock
{
    std::array<char, tcpReceiveBlockSize> data;

    std::size_t readIndex = 0;
    std::size_t writeIndex = 0;
};

struct TCPReceiveBuffer
{
    std::deque<TCPReceiveBlock> blocks;

    std::size_t usedBytes = 0;
};


// Define the role of each socket managed by the NetworkServer.
enum class SocketType : std::uint8_t
{
    TCPListener = 0,
    TCPConnection,
    UDP
};

// Store the basic information of a managed socket.
struct SocketObject
{
    // The file descriptor of the socket.
    int socket = -1;

    // The role of the socket.
    SocketType socketType = SocketType::TCPListener;
};

// This class manages both TCP and UDP communication.
// It focuses on data transmission and reception.
// It does not handle game logic or project-specific processes.
class NetworkServer
{
public:
    NetworkServer() = delete;

    // Initialize the network management system.
    static bool Start();

    // Process network events.
    static void Update();

    // Close all managed sockets and release resources.
    static void Stop();

    // Check whether the network server is running.
    static bool IsRunning();

    // Create and register a TCP listening socket.
    static bool TryCreateTCPSocket(std::uint16_t port, int& socket);

    // this will use the std::move to transfor the data
    // wont need to copy the data to the buffer
    // use the && can allow the caller give out the right to this function
    static bool QueueTCPData(int socket, std::vector<char>&& data);
    static SocketIOResult TrySendUDP(int socket, const sockaddr_in& destinationAddress, const char* data, std::size_t dataSize);
    
    // Create and register a UDP socket.
    static bool TryCreateUDPSocket(std::uint16_t port,int& socket);

    // Close and remove a managed socket.
    static bool CloseSocket(int socket);

    // Check whether a socket is managed by the network server.
    static bool HasSocket(int socket);


private:
    // the limit of the listener line of the TCP 
    inline static int listenBacklog = 128;

    // Store all sockets managed by the network server.
    inline static std::unordered_map<int, SocketObject> sockets;

    // Whether the network server is running.
    inline static bool isRunning = false;

    // The file descriptor of the epoll instance.
    // this is for the watching the sockets that we want
    // and get the ready socket events
    inline static int epollFD = -1;
    // The maximum number of events retrieved in one epoll_wait call.
    inline static constexpr int maxEvents = 128;

    // Register a socket in the epoll interest list.
    static bool RegisterSocketEvent(int socket);
    // Remove a socket from the epoll interest list.
    static bool UnregisterSocketEvent(int socket);
    // Modify the events monitored for a registered socket.
    static bool ModifySocketEvent(int socket, std::uint32_t events);

    static SocketIOResult FlushTCPSendBuffer(int socket);

    // The maximum number of connections accepted per listener event.
    inline static constexpr int maxAcceptCount = 32;
    // Process events from a TCP listening socket.
    static void HandleTCPListenerEvent(int socket, std::uint32_t events);

    // Store the send buffer of each TCP connection.
    inline static std::unordered_map<int, TCPSendBuffer> tcpSendBuffers;

    // The maximum pending TCP data size per connection.
    inline static constexpr std::size_t maxTCPPendingBytes = 1024 * 1024;

    // this is prevent a client send a lot of data to let the server leg or became slow
    inline static constexpr std::size_t maxTCPFlushBytes = 64 * 1024;

    // Attempt to send data through a TCP connection.
    // Return the result and the number of bytes sent.
    static SocketIOResult TrySendTCP(int socket, const char* data, std::size_t dataSize, std::size_t& sentBytes);

    // Attempt to send all remaining TCP data without blocking.
    static SocketIOResult TrySendTCPRemaining(int socket, const char* data, std::size_t dataSize, std::size_t& totalSentBytes);

    // The maximum number of bytes received in one recv call.
    // the sending bytes should be lower then 1500(good is 1200)
    // it wont make the data spec by the MTU
    inline static constexpr std::size_t tcpReceiveBufferSize = 4096;
    // The maximum number of receive attempts per TCP connection event.
    inline static constexpr int maxTCPReceiveCount = 16;
    // Process events from a TCP connection socket.
    static void HandleTCPConnectionEvent(int socket, std::uint32_t events);


    // TCP receive buffers for each TCP connection
    inline static std::unordered_map<int, TCPReceiveBuffer> tcpReceiveBuffers;
    // Maximum capacity of each TCP receive buffer
    inline static constexpr std::size_t maxTCPReceiveBlockCount = 32;

    // Receive TCP data directly into the receive buffer
    static SocketIOResult TryReceiveTCP(int socket, std::size_t& receivedBytes);
    // Get the number of unread bytes in the TCP receive buffer
    static std::size_t GetTCPReadableBytes(int socket);

    // Peek TCP data without consuming it
    static bool TryPeekTCPData(int socket, std::size_t dataSize, std::vector<char>& temporaryBuffer, const char*& data);

    // Consume processed data from the TCP receive buffer
    static bool TryConsumeTCPData(int socket, std::size_t dataSize);


    // UDP receive buffer management
    inline static std::unordered_map<int, UDPReceiveBuffer> udpReceiveBuffers;
    // Shared UDP receive block pool
    inline static UDPReceiveBlockPool udpReceiveBlockPool;
    // The maximum number of receive attempts per UDP event.
    inline static constexpr int maxUDPReceiveCount = 32;

    inline static constexpr std::size_t maxUDPReceiveBlockCount = 32;

    inline static constexpr std::size_t udpSendBufferSize = 1200;
    // The maximum supported UDP payload size.
    inline static constexpr std::size_t udpReceiveBufferSize = udpReceiveDatagramSize;

    // Process events from a UDP socket.
    static void HandleUDPEvent(int socket, std::uint32_t events);
    static void ReleaseUDPReceiveBuffer(UDPReceiveBuffer& receiveBuffer);

    static SocketIOResult TryReceiveUDP(int socket, std::size_t& receivedBytes);
    static bool TryPeekUDPData(int socket, const UDPReceiveData*& data);
    static bool TryConsumeUDPData(int socket);

    static std::size_t GetUDPReadableDatagramCount(int socket);
    static SocketIOResult TryDiscardUDPData(int socket);

};