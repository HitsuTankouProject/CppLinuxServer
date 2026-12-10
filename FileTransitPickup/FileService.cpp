#include "FileService.h"

#include <iostream>
#include <fstream>
#include <system_error>
#include <algorithm>

// rootDirectory_(rootDirectory)=> init the rootDirectory_ = rootDirectory
// {rootDirectory_ = rootDirectory}=> init the rootDirectory_ first and change it's value to rootDirectory later
FileService::FileService(const std::filesystem::path& rootDirectory)
    : rootDirectory_(rootDirectory){ }

// Trying to get the FileInfo throught the file's path
// filePath = the hole file's path
bool FileService::TryGetFileInfo(const std::string& fileName, FileInfo& fileInfo) const
{
    // to pretend it is a path
    // beacuse I need the std::filesystem::path void to check the file is that positive to use
    const std::filesystem::path requestedPath(fileName);

    // Only allow file names in the root directory.
    // check the file's name is that empty
    // check the file's name is that a absolute path
    // check the file's name is that have a parent path
    // . and .. is a special case
    // . = this folder, .. = the parent folder
    if (requestedPath.empty() || requestedPath.is_absolute() || requestedPath.has_parent_path() ||
        fileName == "." || fileName == "..") return false;

    // reunite to the full path
    const std::filesystem::path fullPath = rootDirectory_ / requestedPath;

    std::error_code error;

    // Do not follow symbolic links
    // like short cut
    if (std::filesystem::is_symlink(fullPath, error) || error) return false; 

    // check the file isnt a regular file
    if (!std::filesystem::is_regular_file(fullPath, error) || error) return false;

    const std::uintmax_t fileSize = std::filesystem::file_size(fullPath, error);

    if (error)
    {
        std::cout << "FileService::TryGetFileInfo() fail " << std::endl;
        std::cout << "fail name : " << error.category().name() << std::endl;
        std::cout << "fail code : " << error.value() << std::endl;
        std::cout << "fail message : " << error.message() << std::endl;

        return false;
    }

    // fill up the fileInfo
    fileInfo.fileName_ = fileName;
    fileInfo.fileSize_ = fileSize;

    return true;
}

// List -> all the files inside the file we find
std::vector<FileInfo> FileService::ListFiles() const
{
    // build the return result
    std::vector<FileInfo> fileList;
    // error_code of the takeing error information
    // the default = 0(false) and meant success
    // it like throw by more light
    std::error_code error;

    // get all the child files throught the file's path
    // even the file(rootDirectory_) is empty it wont be error
    // but it just take the child's file wont take the child child's file
    // if I want to get all the files(include the child child's file)
    // will use recursive_directory_iterator
    std::filesystem::directory_iterator directory(rootDirectory_, error);

    if (error) 
    {
        std::cout << "FileService::ListFiles() fail " << std::endl;
        std::cout << "fail name : " << error.category().name() << std::endl;
        std::cout << "fail code : " << error.value() << std::endl;
        std::cout << "fail message : " << error.message() << std::endl;
    
        // return to a null victor
        return fileList;
    }

    // = C# foreach
    for (const auto& entry : directory)
    {
        // check the file isnt a link
        // like file's short cut
        // if true skip it
        if (entry.is_symlink(error) || error)
        {
            error.clear();
            continue;
        }

        // check the file isnt a regular file
        // even a file.xxx(i create) still can take
        // but it will skip the folder(folder is Directory, not regular file)
        if (!entry.is_regular_file(error) || error)
        {
            error.clear();
            continue;
        }

        
        FileInfo fileInfo;

        if (TryGetFileInfo(entry.path().filename().string(), fileInfo)) fileList.push_back(fileInfo);
    }

    return fileList;
}


bool FileService::TryReadFile(const std::string& fileName, std::uintmax_t offset, std::vector<char>& buffer) const
{
    // empty the buffer
    buffer.clear();

    FileInfo fileInfo;
    // try to get the file data
    if (!TryGetFileInfo(fileName, fileInfo)) return false;
    // check the starting location is bigger then the file's size or not
    if (offset > fileInfo.fileSize_) return false;

    const std::filesystem::path fullPath = rootDirectory_ / fileName;

    //open file at binary
    std::ifstream file(fullPath, std::ios::binary);

    // check can open success or not
    if (!file.is_open()) return false;

    // get the bytes need to read
    const std::uintmax_t remainingBytes = fileInfo.fileSize_ - offset;

    // every time it reads bytes wont over then the maxBytes_
    // change the maxBytes_ can change the reading speed
    const std::uintmax_t bytesToRead = std::min(remainingBytes, maxBytes_);
    // check the bytesToRead isnt == 0 or over the max limit 
    if (bytesToRead == 0 || bytesToRead > buffer.max_size()) return true;

    // got the streamoff and streamsize limits.
    const std::uintmax_t streamoffCanHandleMaxByte = static_cast<std::uintmax_t>(std::numeric_limits<std::streamoff>::max());
    const std::uintmax_t streamsizeCanHandleMaxByte = static_cast<std::uintmax_t>(std::numeric_limits<std::streamsize>::max());
    // check the offset is over then the streamoff limit or not 
    // check the bytesToRead is over then the streamsize limit or not 
    if (offset > streamoffCanHandleMaxByte || bytesToRead > streamsizeCanHandleMaxByte) return false;

    // set the taeget location i want to read 
    file.seekg(static_cast<std::streamoff>(offset));

    if (!file) return false;

    // to extend the buffer size to the bytesToRead volume
    // to make sure it wont be not enough volume to store the data
    buffer.resize(static_cast<std::size_t>(bytesToRead));

    const std::streamsize bytesToReadSize = static_cast<std::streamsize>(bytesToRead);
    // file.read(*buffer point, the data size write inside to the buffer)
    // buffer.data()= the pointer of the std::vector<char>*
    file.read(buffer.data(), bytesToReadSize);

    // file.gcount() = how much it actually read
    // check is it read data as I want
    if (file.gcount() != bytesToReadSize)
    {
        buffer.clear();
        return false;
    }

    return true;


}
bool FileService::TryGetBinaryFile( const FileInfo& fileInfo, std::ifstream& file) const
{
    const std::filesystem::path fullPath = rootDirectory_ / fileInfo.fileName_;

    // Close the previously opened file
    if (file.is_open()) file.close();
    
    file.clear();
    //open file at binary
    file.open(fullPath, std::ios::binary);

    // check can open success or not
    return file.is_open();
}

bool FileService::TryReadBinaryFile(std::ifstream& file, const FileInfo& fileInfo, std::uintmax_t offset, std::vector<char>& buffer) const
{
    // empthy the buffer store
    buffer.clear();

    // Check whether the file is open
    if (!file.is_open()) return false;

    // Check whether offset is valid
    if (offset > fileInfo.fileSize_) return false;

    // Calculate remaining bytes
    const std::uintmax_t remainingBytes = fileInfo.fileSize_ - offset;

    // Read up to maxBytes_ each time
    const std::uintmax_t bytesToRead = std::min(remainingBytes, maxBytes_);

    // if end of file
    if (bytesToRead == 0) return true;

    // Check buffer capacity
    if (bytesToRead > buffer.max_size()) return false;

    // got the streamoff and streamsize limits.
    // both are getting the limit of the offset and size of read
    // use to be the uintmax_t max (according the offset or bytesToRead type)
    // Get streamoff / streamsize limits → Convert to uintmax_t
    const std::uintmax_t streamoffCanHandleMaxByte = static_cast<std::uintmax_t>(std::numeric_limits<std::streamoff>::max());
    const std::uintmax_t streamsizeCanHandleMaxByte = static_cast<std::uintmax_t>( std::numeric_limits<std::streamsize>::max());

    // check the offset is over then the streamoff limit or not 
    // check the bytesToRead is over then the streamsize limit or not 
    if (offset > streamoffCanHandleMaxByte || bytesToRead > streamsizeCanHandleMaxByte) return false;

    // Move reading position
    // it will changing the file so it cant be const(just reading)
    file.seekg(static_cast<std::streamoff>(offset));

    // check the seekg is success or not 
    if (!file) return false;

    // changing the the buffer's size the bytesToRead
    buffer.resize(static_cast<std::size_t>(bytesToRead));

    // file.read(...) is need the type of streamsize(have +-)
    const std::streamsize bytesToReadSize = static_cast<std::streamsize>(bytesToRead);

    // Read binary data
    // putting inside to the buffer
    file.read(buffer.data(), bytesToReadSize);

    // checking the data's size is same of I want to read
    if (file.gcount() != bytesToReadSize)
    {
        // if not the same(maybe readind extra / less )
        // clean the buffer data
        buffer.clear();
        return false;
    }

    return true;
}


