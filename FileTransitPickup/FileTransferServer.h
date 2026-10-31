#pragma once

#include "FileService.h"

#include <filesystem>
#include <string>

class FileTransferServer
{
public:
    // For init the header Folder which is get data/ download file from
    explicit FileTransferServer( const std::filesystem::path& rootDirectory);

    // Recive the Client request and 
    // And try to Send the file to client when the request is success
    bool TryHandleClient(int clientSocket);

private:

    // try to send the file to client
    bool TrySendFile( int clientSocket, const std::string& fileName);

    // the file can send  will put in here
    // set in init
    FileService fileService_;
};