#pragma once
#include <fstream>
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

    // it will return to can I get the file or not
    // FileInfo only have the name and sizes
    bool TryGetFileInfo(const std::string& fileName, FileInfo& fileInfo) const;

    // List -> all the child files throught the file's path
    std::vector<FileInfo> ListFiles() const;

    // Try Read The File by part
    // it allow me can read the data by part and part
    // wont read the whole File once time
    // offset = the start of this part read
    // buffer = the data it read 
    bool TryReadFile(const std::string& fileName, std::uintmax_t offset, std::vector<char>& buffer) const;

    // Try get file in binary
    // use to sending the file to client
    bool TryGetBinaryFile(const FileInfo& fileInfo, std::ifstream& file) const;

    // Try real the binary file
    // use to sending the file to client
    // file.seekg and read will change the file so it cant be const;
    bool TryReadBinaryFile(std::ifstream& file, const FileInfo& fileInfo, std::uintmax_t offset, std::vector<char>& buffer) const;


private:
    // this is store the file's path we want to fine 
    // it will refresh every time when I use the FileService(path)
    std::filesystem::path rootDirectory_;

    // 1 Kib = 1024 bytes
    static constexpr std::uintmax_t kibibyte_ = 1024;
    // the Kib of once read
    static constexpr std::uintmax_t maxKibForOneRead_ = 64;
    // the total byte of once read
    static constexpr std::uintmax_t maxBytes_ = kibibyte_ * maxKibForOneRead_;


};