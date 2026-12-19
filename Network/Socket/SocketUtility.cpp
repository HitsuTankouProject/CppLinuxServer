#include "SocketUtility.h"
#include <fcntl.h>

/*
basicaily is running this 
    bool Process{
    const int flags = fcntl(socket, F_GETFL, 0);

    if (flags == -1) return false;

    if (fcntl(socket, F_SETFL, flags | O_NONBLOCK) == -1)
        return false;

    return true;
    }
*/
bool SocketUtility::SetNonBlocking(int socket, bool enabled)
{
    // Get the current file status flags of the socket.
    // in Linux, Socket is a File Descriptor
    const int flags = fcntl(socket, F_GETFL, 0);

    // if return -1 can use [errno] find the reason
    if (flags == -1) return false;

    // Enable or disable non-blocking mode while preserving other flags.
    // the enabled is a switch to the data needed to wait or not
    // O_NONBLOCK is a fixed value = 10 00 00 00 00 00(2048) in Linux x86-64
    // if true, flags | O_NONBLOCK will set the first bit became 1 
    // and start the Non-blocking Mode
    // if false, flags & ~O_NONBLOCK will set the first became 0 
    // and off the Non-blocking Mode
    // ~O_NONBLOCK = the bits opposite off O_NONBLOCK (01 11 11 11 11 11)
    const int updatedFlags = enabled? flags | O_NONBLOCK: flags & ~O_NONBLOCK;

    // Apply the updated flags to the socket.
    // fcntl(change socket, instruction, the calulated new flag)
    // 0 is setting success, -1 is fail
    return fcntl(socket, F_SETFL, updatedFlags) != -1;
}

bool SocketUtility::IsNonBlocking(int socket)
{
    // Get the current file status flags of the socket.
    const int flags = fcntl(socket, F_GETFL, 0);

    if (flags == -1) return false;

    // Check whether the non-blocking flag is enabled.
    return (flags & O_NONBLOCK) != 0;
}