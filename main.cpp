#include <iostream>
#include <iomanip>
#include <cassert>
#include <thread>
#include <chrono>

#include "ServerCore/ServerTime.h"
#include "ServerCore/ServerLoop.h"

int main()
{
    // Test 1: Initial state.
    assert(!ServerLoop::IsRunning());
    assert(ServerLoop::GetTickRate() == 60);

    std::cout << "Initial State Test Passed!\n";

    // Test 2: Tick rate configuration.
    assert(ServerLoop::SetTickRate(30));
    assert(ServerLoop::GetTickRate() == 30);

    assert(!ServerLoop::SetTickRate(0));
    assert(ServerLoop::GetTickRate() == 30);

    assert(ServerLoop::SetTickRate(60));

    std::cout << "Tick Rate Test Passed!\n";

    // Test 3: Server loop execution.
    constexpr std::uint64_t targetTickCount = 10;

    std::uint64_t updateCount = 0;
    double lastServerTime = 0.0;

    std::cout << std::fixed << std::setprecision(6);

    ServerLoop::Run([&]()
    {
        ++updateCount;

        assert(ServerLoop::IsRunning());
        assert(ServerTime::IsStarted());

        const double currentServerTime =
            ServerTime::GetServerTime();

        const double currentDeltaTime =
            ServerTime::GetDeltaTime();

        assert(currentServerTime >= lastServerTime);
        assert(currentDeltaTime >= 0.0);
        assert(ServerTime::GetTickCount() == updateCount);

        std::cout
            << "Tick: " << updateCount
            << " | ServerTime: " << currentServerTime
            << " | DeltaTime: " << currentDeltaTime
            << '\n';

        lastServerTime = currentServerTime;

        // Test 4: Prevent changing the tick rate while running.
        assert(!ServerLoop::SetTickRate(30));
        assert(ServerLoop::GetTickRate() == 60);

        // Test 5: Prevent nested server loops.
        ServerLoop::Run([]()
        {
            assert(false && "Nested ServerLoop was executed!");
        });

        // Test 6: Simulate processing that exceeds the tick interval.
        if (updateCount == 5)
        {
            std::this_thread::sleep_for(
                std::chrono::milliseconds(50));
        }

        // Check the delta time after the delayed tick.
        if (updateCount == 6)
        {
            assert(currentDeltaTime >= 0.05);
            std::cout << "Tick Overrun Test Passed!\n";
        }

        // Test 7: Stop the server loop.
        if (updateCount >= targetTickCount)
        {
            ServerLoop::Stop();
        }
    });

    assert(!ServerLoop::IsRunning());
    assert(updateCount == targetTickCount);
    assert(ServerTime::GetTickCount() == targetTickCount);

    std::cout << "Server Loop Execution Test Passed!\n";
    std::cout << "Running Tick Rate Protection Test Passed!\n";
    std::cout << "Nested Run Protection Test Passed!\n";
    std::cout << "Stop Test Passed!\n";

    std::cout << "--------------------------------\n";
    std::cout << "All ServerLoop Tests Passed!\n";

    return 0;
}