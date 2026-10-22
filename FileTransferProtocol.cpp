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
