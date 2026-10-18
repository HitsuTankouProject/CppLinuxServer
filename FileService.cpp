#include "FileService.h"

#include <iostream>
#include <system_error>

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

