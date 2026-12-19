#include "ServerTime.h"

// it will calling went the server start
// (power on / the process start)
void ServerTime::Start()
{
    // Prevent the server time from being initialized again.
    if (isStarted) return;

    // Get the current monotonic clock time.
    // Clock = std::chrono::steady_clock
    const Clock::time_point currentTime = Clock::now();

    // Initialize the starting time and previous frame time.
    startTime = currentTime;
    previousTime = currentTime;

    // Initialize the server time and delta time.
    serverTime = 0.0;
    deltaTime = 0.0;

    // Initialize the tick counter.
    tickCount = 0;

    // Mark the server time as initialized.
    isStarted = true;
}

// it just update the Timer only
// it wont at any update work inside
void ServerTime::Update()
{
    // Ensure that the server time has been initialized.
    if (!isStarted) return;

    // Get the current monotonic clock time.
    const Clock::time_point currentTime = Clock::now();

    // Calculate the elapsed time since the server started.
    serverTime = std::chrono::duration<double>(currentTime - startTime).count();

    // Calculate the elapsed time since the previous update.
    deltaTime = std::chrono::duration<double>(currentTime - previousTime).count();

    // Store the current time for the next update.
    previousTime = currentTime;

    // Increase the server tick counter.
    tickCount++;
}

double ServerTime::GetServerTime()
{
    return serverTime;
}

double ServerTime::GetDeltaTime()
{
    return deltaTime;
}

std::uint64_t ServerTime::GetTickCount()
{
    return tickCount;
}

bool ServerTime::IsStarted()
{
    return isStarted;
}