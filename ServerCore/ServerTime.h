#pragma once

#include <chrono>
#include <cstdint>



// the pubic method in server
// this for the time work
// like the get the deltaTime
// or the game / project time
class ServerTime
{
public:
    ServerTime() = delete;

    // Initialize the server time.
    static void Start();

    // Update the time at the beginning of each server frame.
    static void Update();

    // Get the elapsed time since the server started.
    static double GetServerTime();

    // Get the elapsed time between two server frames.
    static double GetDeltaTime();

    // Get the total number of server updates.
    static std::uint64_t GetTickCount();

    // Check whether the server time has been initialized.
    static bool IsStarted();

private:

    // #defind Clock std::chrono::steady_clock
    using Clock = std::chrono::steady_clock;

    // server started time
    inline static Clock::time_point startTime{};
    // the last updated server time
    inline static Clock::time_point previousTime{};

    // how long the server started
    inline static double serverTime = 0.0;
    // the delta time of the process calu which need time
    inline static double deltaTime = 0.0;

    // count how many update that the server ran
    inline static std::uint64_t tickCount = 0;

    inline static bool isStarted = false;
};