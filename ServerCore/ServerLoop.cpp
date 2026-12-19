#include "ServerLoop.h"
#include "ServerTime.h"
#include <thread>

// setting the Tick Rate
// the default will be 60 ticks
bool ServerLoop::SetTickRate(std::uint32_t targetTickRate)
{
    // Prevent changing the tick rate while the server is running.
    if (isRunning) return false;

    // Prevent an invalid tick rate.
    if (targetTickRate == 0) return false;

    // Update the target tick rate.
    tickRate = targetTickRate;

    // Calculate the target time interval between server ticks.
    tickInterval = std::chrono::duration<double>(1.0 / tickRate);

    return true;
}

// the main process of the server run
// more like the main, but it only update the every server will use
// like time
void ServerLoop::Run(const std::function<void()>& updateFunction)
{
    // Prevent repeated execution or an invalid update function.
    if (isRunning || !updateFunction) return;

    // Initialize the server time.
    ServerTime::Start();

    isRunning = true;

    while (isRunning)
    {
        // Record the starting time of the current tick.
        const Clock::time_point tickStartTime = Clock::now();

        // Update the shared server time.
        ServerTime::Update();

        // Execute the server update process.
        updateFunction();

        // Stop immediately if requested during the update.
        if (!isRunning) break;

        // Calculate the target starting time of the next tick.
        const auto nextTickTime = tickStartTime + tickInterval;

        // Wait until the next tick.
        std::this_thread::sleep_until(nextTickTime);
    }
}

bool ServerLoop::IsRunning()
{
    return isRunning;
}

std::uint32_t ServerLoop::GetTickRate()
{
    return tickRate;
}

// Request the server main loop to stop.
void ServerLoop::Stop()
{
    isRunning = false;
}