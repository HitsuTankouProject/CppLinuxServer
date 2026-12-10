#include "FileRequestHandler.h"

#include "../Network/TcpConnection.h"
#include "FileTransferProtocol.h"

#include <array>
#include <vector>

// clientSocket is the road of try to receive from which channel
// & fileName is ~= out string fileName in c#
bool FileRequestHandler::TryReceiveDownloadRequest(int clientSocket, std::string& fileName)
{
    fileName.clear();

    // 1. Receive Command (1 Byte)
    char commandBuffer = 0;

    // check is that reciving data or not
    if (!TcpConnection::TryReceiveChunk( clientSocket, &commandBuffer, sizeof(commandBuffer))) return false;

    const auto command = static_cast<FileCommand>(static_cast<unsigned char>(commandBuffer));

    if (command != FileCommand::Download) return false;

    // 2. Receive File Name Length (2 Bytes)
    std::array<char, FileTransferProtocol::fileNameLengthSize_> lengthBuffer{};

    if (!TcpConnection::TryReceiveChunk(clientSocket, lengthBuffer.data(),lengthBuffer.size())) return false;

    const std::uint16_t fileNameLength = FileTransferProtocol::DecodeFileNameLength( lengthBuffer.data() );

    // 3. Validate File Name Length
    if (fileNameLength == 0 || fileNameLength > maxFileNameLength_) return false;

    // 4. Receive File Name
    std::vector<char> nameBuffer(fileNameLength);

    if (!TcpConnection::TryReceiveChunk( clientSocket, nameBuffer.data(), nameBuffer.size())) return false;

    // 5. Convert received bytes to string
    fileName.assign(nameBuffer.data(), nameBuffer.size() );

    return true;
}