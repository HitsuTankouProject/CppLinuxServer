#include "FileTransferServer.h"

#include "FileRequestHandler.h"
#include "FileTransferProtocol.h"
#include "../Network/TcpConnection.h"

#include <fstream>
#include <array>
#include <cstdint>
#include <iostream>
#include <limits>
#include <vector>

// set up the file path
FileTransferServer::FileTransferServer( const std::filesystem::path& rootDirectory)
: fileService_(rootDirectory)
{
}

bool FileTransferServer::TryHandleClient(int clientSocket)
{
    // create a string of file's name
    std::string fileName;

    // Receive download request from client.
    // got the file's name
    if (!FileRequestHandler::TryReceiveDownloadRequest( clientSocket, fileName))
    {
        std::cerr << "Invalid download request\n";
        return false;
    }

    std::cout << "Requested file: " << fileName << '\n';

    
    return TrySendFile(clientSocket, fileName);
}

bool FileTransferServer::TrySendFile( int clientSocket, const std::string& fileName)
{
    // perpare a file's name and size store
    FileInfo fileInfo;

    // Check whether the requested file exists.
    // find the same name file(it only find the child one(can set the rule in FileServer.cpp))
    // double check on the file's size
    // about the checking can be increase the FileInfo data
    if (!fileService_.TryGetFileInfo(fileName, fileInfo) || fileInfo.fileSize_ > std::numeric_limits<std::uint64_t>::max())
    {
        // sending back the result to client
        const char response = static_cast<char>(FileResponse::FileNotFound);
        // using the same socket
        TcpConnection::TrySendChunk( clientSocket, &response, sizeof(response));

        return false;
    }

    std::ifstream file;
    // checking the file can open or not
    if (!fileService_.TryGetBinaryFile(fileInfo, file))
    {
        const char response = static_cast<char>(FileResponse::FileNotFound);
        TcpConnection::TrySendChunk(clientSocket, &response, sizeof(response));
        return false;
    }

    // sending back the result to client
    const char response = static_cast<char>(FileResponse::Success);

    // if the result cant sending propuily, wont do the send file process
    if (!TcpConnection::TrySendChunk(clientSocket, &response, sizeof(response))) return false;

    // Encode and send file size.
    // create a file size buffers
    // it's tolding the client how many data will recive
    std::array<char, FileTransferProtocol::fileHeaderSize_> headerBuffer{};
    // create the headerBuffer
    FileTransferProtocol::EncodeFileSize( static_cast<std::uint64_t>(fileInfo.fileSize_), headerBuffer.data());
    // sending to the client
    // also if cant send it -> wont send the really file
    // because it cant send it and the client didnt know what is those recived files
    if (!TcpConnection::TrySendChunk( clientSocket, headerBuffer.data(), headerBuffer.size())) return false;

    // Send file data in chunks

    // the chunks number
    // is more like what is the starting part of the chunk data starting in the file
    std::uintmax_t offset = 0;
    // the data inside the chunk
    std::vector<char> buffer;

    // try to take the chunk and send to client
    while (offset < fileInfo.fileSize_)
    {
        // checking is that can read the file and put in buffer
        if (!fileService_.TryReadBinaryFile(file, fileInfo, offset, buffer))return false;
        if (buffer.empty()) return false;

        // try to send it 
        if (!TcpConnection::TrySendChunk( clientSocket, buffer.data(), buffer.size())) return false;

        offset += buffer.size();
    }

    std::cout << "File transfer completed: " << fileName << '\n';

    return true;
}