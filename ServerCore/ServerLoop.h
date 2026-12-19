#pragma once

#include <chrono>
#include <cstdint>
#include <functional>

// this is the main Server run
// a game server might have more then one server
// like account or game server
// this 
// but in this moment, i dont know is that needed to spec 
// or just one server doing 2 server staff
class ServerLoop
{
public:
    ServerLoop() = delete;

    // Start the server loop.
    static void Run(const std::function<void()>& updateFunction);

    // Request the server loop to stop.
    static void Stop();

    // Check whether the server loop is running.
    static bool IsRunning();

    // Get the configured server tick rate.
    static std::uint32_t GetTickRate();

    static bool SetTickRate(std::uint32_t targetTickRate);

private:
    using Clock = std::chrono::steady_clock;
 
    inline static std::uint32_t tickRate = 60;

    // The target time interval between two consecutive server ticks.
    inline static std::chrono::duration<double> tickInterval{1.0 / tickRate};
    // the switch the server loop
    inline static bool isRunning = false;
};