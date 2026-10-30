
#pragma once

#include <string>
#include <cstdint>

class FileRequestHandler
{
public:
    static bool TryReceiveDownloadRequest(int clientSocket, std::string& fileName );

private:
    static constexpr std::uint16_t maxFileNameLength_ = 0xFF;
};
