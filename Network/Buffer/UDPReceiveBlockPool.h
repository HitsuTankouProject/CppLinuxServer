#pragma once

#include <array>
#include <cstddef>
#include <deque>
#include <memory>
#include <vector>
#include <netinet/in.h>

inline constexpr std::size_t udpReceiveDatagramSize = 1200;
inline constexpr std::size_t udpReceiveBlockSize = 32;

struct UDPReceiveData
{
    int socket = -1;

    sockaddr_in senderAddress{};

    std::array<char, udpReceiveDatagramSize> data;

    std::size_t dataSize = 0;
};

struct UDPReceiveBlock
{
    std::array<UDPReceiveData, udpReceiveBlockSize> datagrams;

    std::size_t readIndex = 0;

    std::size_t writeIndex = 0;
};

struct UDPReceiveBuffer
{
    std::deque<std::unique_ptr<UDPReceiveBlock>> blocks;

    std::size_t usedDatagramCount = 0;
};

class UDPReceiveBlockPool
{
public:
    UDPReceiveBlockPool() = default;

    UDPReceiveBlockPool(const UDPReceiveBlockPool&) = delete;
    UDPReceiveBlockPool& operator=(const UDPReceiveBlockPool&) = delete;

    std::unique_ptr<UDPReceiveBlock> AcquireBlock();

    void ReturnBlock(std::unique_ptr<UDPReceiveBlock> block);

    void ReleaseUnusedBlocks();

    std::size_t GetAllocatedBlockCount() const;

    std::size_t GetAvailableBlockCount() const;

    std::size_t GetInUseBlockCount() const;

    bool Clear();

    bool TryReuseOldestBlock(UDPReceiveBuffer& receiveBuffer);

private:
    std::vector<std::unique_ptr<UDPReceiveBlock>>availableBlocks;

    std::size_t allocatedBlockCount = 0;

    static constexpr std::size_t maxBlockCount = 128;

    static constexpr std::size_t highWatermark = 64;

    static constexpr std::size_t lowWatermark = 16;
};