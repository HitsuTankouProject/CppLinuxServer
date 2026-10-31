#include "FileTransferProtocol.h"

    // the file's size cutting process
    // fileSize = the file need to be cut (each size)
    // multi target bytes files storer (each size)
    // the storer volum should at least 8(because uint64_t is 8 bytes)
    // hexadecimal=> 16 => 10
    void FileTransferProtocol::EncodeFileSize(std::uint64_t fileSize, char* buffer)
    {
        for (std::size_t byteIndex = 0; byteIndex < fileHeaderSize_; byteIndex++)
        {
            // Big-endian tech
            // it will put the highest byte in the frount
            // 0x12345678 => 0x12,0x34,0x56,0x78
            // 1. shift is designed take which Byte ( Calculate the right shift value )
            // fileSize=>8 bytes, use byteIndex can take the target Byte
            // - 1 is because array[] is start in 0
            // shift value should become lower and lower 
            const std::size_t shift = (fileHeaderSize_ - 1 - byteIndex) * bitsPerByte_;
            // 2. add to the buffer
            // (fileSize >> shift) is to forcus on the target byte
            // & byteMask_ is using to take the lower byte inside the (fileSize >> shift)
            buffer[byteIndex] = static_cast<char>( (fileSize >> shift) & byteMask_);
        }
    }

    // reunite to the full file's size
    std::uint64_t FileTransferProtocol::DecodeFileSize(const char* buffer)
    {
        // result
        std::uint64_t fileSize = 0;

        for (std::size_t byteIndex = 0; byteIndex < fileHeaderSize_; byteIndex++)
        {
            // 1. (fileSize << bitsPerByte_) left shift to allow putting the next part of size
            // 2. static_cast<unsigned char>(buffer[byteIndex]) = take the next part of size
            // unsigned char => no +- it using the hole byte
            // 3. use or(|) to add together
            fileSize = (fileSize << bitsPerByte_) | static_cast<unsigned char>(buffer[byteIndex]);
        }

        // return result
        return fileSize;
    }

void FileTransferProtocol::EncodeFileNameLength(std::uint16_t nameLength, char* buffer)
{
    for (std::size_t byteIndex = 0; byteIndex < fileNameLengthSize_; byteIndex++)
    {
        // Big-endian tech
        // 1. (fileNameLengthSize_ - 1 - byteIndex) target the target byte location
        // 2. get the right shift value
        const std::size_t shift = (fileNameLengthSize_ - 1 - byteIndex) * bitsPerByte_;

        // 1. (nameLength >> shift) shift the target byte to the last bytes
        // 2. & byteMask_ is using to take the lower byte inside the (fileSize >> shift)
        buffer[byteIndex] = static_cast<char>((nameLength >> shift) & byteMask_);
    }
}

std::uint16_t FileTransferProtocol::DecodeFileNameLength(const char* buffer)
{
    // result
    std::uint16_t nameLength = 0;

    for (std::size_t byteIndex = 0; byteIndex < fileNameLengthSize_; byteIndex++)
    {
        // 1. (nameLength << bitsPerByte_) left shift to give out the 00 empty space for the next data
        // 2. static_cast<unsigned char>(buffer[byteIndex]) = take the next data (part)
        // 3. use or(|) to add together
        nameLength = static_cast<std::uint16_t>( (nameLength << bitsPerByte_) | static_cast<unsigned char>(buffer[byteIndex]));
    }

    // return to result
    return nameLength;
}