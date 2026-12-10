#pragma once
#include <cstdint>
#include <netinet/in.h>

// this Checking should be TCP
// but it only do at inside the server to other server
// wont public it 
struct SessionObject{

    // which Account
    std::uint64_t accountId;

    // about the IP and prot
    // -> using to send the UDP
    sockaddr_in udpEndpoint{};
    // last time of the last accuss
    std::int64_t lastSeenAt;
    // if !udpBound -> udpEndpoint() should be empty
    // Whether UDP endpoint has been authenticated and bound
    bool udpBound = false;
};