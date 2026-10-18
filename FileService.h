#pragma once
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

struct FileInfo
{
    std::string fileName_ = "";
    std::uintmax_t fileSize_  = 0;
};
class FileService
{
public:
    // explicit is to avoid othes change the class to other class
    // like stop someone (int) a float obj
    // [const std::filesystem::path&] is only read the path -> not copy
    // use to be the file's path we want 
    explicit FileService(const std::filesystem::path& rootDirectory);

    // it will return to can I get the files
    bool TryGetFileInfo( const std::string& fileName, FileInfo& fileInfo ) const;

    // List -> all the child files throught the file's path
    std::vector<FileInfo> ListFiles() const;

private:
    // this is store the file's path we want to fine 
    // it will refresh every time when I use the FileService(path)
    std::filesystem::path rootDirectory_;
};