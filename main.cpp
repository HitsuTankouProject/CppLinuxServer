#include <iostream>
#include <iomanip>
#include <thread>
#include <chrono>
#include <cassert>
#include <cmath>

#include "ServerCore/ServerTime.h"

int main()
{
    // Test 1: Initial state.
    assert(!ServerTime::IsStarted());

    ServerTime::Update();
    assert(ServerTime::GetTickCount() == 0);

    std::cout << "Initial State Test Passed!\n";

    // Test 2: Start the server time.
    ServerTime::Start();

    assert(ServerTime::IsStarted());
    assert(ServerTime::GetServerTime() == 0.0);
    assert(ServerTime::GetDeltaTime() == 0.0);
    assert(ServerTime::GetTickCount() == 0);

    std::cout << "Start Test Passed!\n";

    // Test 3: Update the server time.
    double lastServerTime = 0.0;

    constexpr int testCount = 5;
    constexpr auto waitTime = std::chrono::milliseconds(100);

    std::cout << std::fixed << std::setprecision(6);

    for (int i = 0; i < testCount; ++i)
    {
        std::this_thread::sleep_for(waitTime);

        ServerTime::Update();

        const double currentServerTime = ServerTime::GetServerTime();
        const double currentDeltaTime = ServerTime::GetDeltaTime();

        assert(currentServerTime > lastServerTime);
        assert(currentDeltaTime > 0.0);
        assert(ServerTime::GetTickCount() ==
               static_cast<std::uint64_t>(i + 1));

        // Check the relationship between server time and delta time.
        const double expectedDeltaTime =
            currentServerTime - lastServerTime;

        assert(std::abs(currentDeltaTime - expectedDeltaTime) < 0.000001);

        std::cout
            << "Tick: " << ServerTime::GetTickCount()
            << " | ServerTime: " << currentServerTime
            << " | DeltaTime: " << currentDeltaTime
            << '\n';

        lastServerTime = currentServerTime;
    }

    std::cout << "Update Test Passed!\n";

    // Test 4: Time should remain unchanged within the same frame.
    const double savedServerTime = ServerTime::GetServerTime();
    const double savedDeltaTime = ServerTime::GetDeltaTime();
    const std::uint64_t savedTickCount = ServerTime::GetTickCount();

    std::this_thread::sleep_for(waitTime);

    assert(ServerTime::GetServerTime() == savedServerTime);
    assert(ServerTime::GetDeltaTime() == savedDeltaTime);
    assert(ServerTime::GetTickCount() == savedTickCount);

    std::cout << "Frame Time Consistency Test Passed!\n";

    // Test 5: Prevent repeated initialization.
    ServerTime::Start();

    assert(ServerTime::GetServerTime() == savedServerTime);
    assert(ServerTime::GetDeltaTime() == savedDeltaTime);
    assert(ServerTime::GetTickCount() == savedTickCount);

    std::cout << "Repeated Start Test Passed!\n";

    std::cout << "--------------------------------\n";
    std::cout << "All ServerTime Tests Passed!\n";

    return 0;
}