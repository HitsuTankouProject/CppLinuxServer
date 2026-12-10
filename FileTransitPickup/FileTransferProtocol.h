#pragma once

#include <cstdint>
#include <cstddef>

enum class FileCommand : std::uint8_t
{
    Download = 0x01
};

enum class FileResponse : std::uint8_t
{
    Success = 0x00,
    FileNotFound = 0x01,
    ReadError = 0x02
};

struct FileHeader
{
    std::uint64_t fileSize = 0;
};

class FileTransferProtocol
{
public:

//File's side
    // cuting the file's size to multi target bytes files
    // sizeof(std::uint64_t) = 8Bytes
    static constexpr std::size_t fileHeaderSize_ = sizeof(std::uint64_t);

    // the file's size cutting process
    static void EncodeFileSize(std::uint64_t fileSize,char* buffer);
    // those multi byte files reunite to the file
    static std::uint64_t DecodeFileSize(const char* buffer);
// end

// file's name

    // the size of file's name allow in
    // uint16_t => 2 bytes
    static constexpr std::size_t fileNameLengthSize_ = sizeof(std::uint16_t);

    // file's name => bytes
    static void EncodeFileNameLength(std::uint16_t nameLength, char* buffer);
    // bytes => file's name
    static std::uint16_t DecodeFileNameLength(const char* buffer);

// end

private:

    // 1 byte = 8 bits
    static constexpr int bitsPerByte_ = 8;
    // get the max of 1 byte can be =>1111 1111=>0xFF
    static constexpr std::uint64_t byteMask_ = 0xFF;
};