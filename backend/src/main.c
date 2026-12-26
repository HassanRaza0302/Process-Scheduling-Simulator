#include "ipc.h"
#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>

int main(void)
{
    int socket_type;
    socklen_t length = sizeof(socket_type);

    if (getsockopt(STDIN_FILENO,
                   SOL_SOCKET,
                   SO_TYPE,
                   &socket_type,
                   &length) != 0 ||
        socket_type != SOCK_STREAM) {

        fprintf(stderr,
                "Start the simulator through the Python application.\n");

        return 1;
    }

    int status = handle_client(STDIN_FILENO);

    close(STDIN_FILENO);

    return status;
}
