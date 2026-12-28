#include "UDPReceiveBlockPool.h"
#include <utility>

std::unique_ptr<UDPReceiveBlock> UDPReceiveBlockPool::AcquireBlock()
{
    // Reuse an available block
    if (!availableBlocks.empty())
    {
        auto block = std::move(availableBlocks.back());

        availableBlocks.pop_back();

        return block;
    }

    // Check the global block capacity
    if (allocatedBlockCount >= maxBlockCount)
        return nullptr;

    // Allocate a new block
    auto block = std::make_unique_for_overwrite<UDPReceiveBlock>();

    allocatedBlockCount++;

    return block;
}

void UDPReceiveBlockPool::ReturnBlock(std::unique_ptr<UDPReceiveBlock> block)
{
    if (!block)return;

    // Reset block indices for reuse
    block->readIndex = 0;
    block->writeIndex = 0;

    // Return ownership to the pool
    availableBlocks.emplace_back(std::move(block));
}

std::size_t UDPReceiveBlockPool::GetAllocatedBlockCount() const
{
    return allocatedBlockCount;
}

std::size_t UDPReceiveBlockPool::GetAvailableBlockCount() const
{
    return availableBlocks.size();
}

std::size_t UDPReceiveBlockPool::GetInUseBlockCount() const
{
    return allocatedBlockCount - availableBlocks.size();
}

bool UDPReceiveBlockPool::Clear()
{
    // Do not clear the pool while blocks are in use
    if (GetInUseBlockCount() != 0) return false;

    // Destroy all available blocks
    availableBlocks.clear();

    allocatedBlockCount = 0;

    return true;
}

void UDPReceiveBlockPool::ReleaseUnusedBlocks()
{
    // Check whether the available block count
    // exceeds the high watermark.
    if (availableBlocks.size() <= highWatermark)
        return;

    // Release unused blocks until the low watermark.
    while (availableBlocks.size() > lowWatermark)
    {
        availableBlocks.pop_back();

        allocatedBlockCount--;
    }
}

bool UDPReceiveBlockPool::TryReuseOldestBlock(UDPReceiveBuffer& receiveBuffer)
{
    if (receiveBuffer.blocks.empty()) return false;

    UDPReceiveBlock& oldestBlock = *receiveBuffer.blocks.front();

    // Calculate the number of unread datagrams.
    const std::size_t discardedDatagramCount = oldestBlock.writeIndex - oldestBlock.readIndex;

    // Create an empty entry at the back.
    receiveBuffer.blocks.emplace_back();

    // Move the oldest block to the back.
    receiveBuffer.blocks.back() = std::move(receiveBuffer.blocks.front());

    receiveBuffer.blocks.pop_front();

    // Update the unread datagram count.
    receiveBuffer.usedDatagramCount -= discardedDatagramCount;

    // Reset the reused block.
    UDPReceiveBlock& reusedBlock = *receiveBuffer.blocks.back();

    reusedBlock.readIndex = 0;
    reusedBlock.writeIndex = 0;

    return true;
}