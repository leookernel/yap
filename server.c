#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <sys/socket.h>
#include <unistd.h>
#include <poll.h>
#define PORT 8080

int main(void)
{
    // this prevents server death by client closing
    signal(SIGPIPE, SIG_IGN);

    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0)
    {
        perror("Socket error");
        return 1;
    }

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(PORT);

    // to prevent "Address already in use" error
    int opt = 1;
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
    {
        perror("Setsockopt error");
        close(server_fd);
        return 1;
    }

    if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0)
    {
        perror("Bind error");
        close(server_fd);
        return 1;
    }

    if (listen(server_fd, 5) < 0)
    {
        perror("Listen error");
        close(server_fd);
        return 1;
    }

    printf("Escuchando en puerto %d\n", PORT);

    while (1)
    {
        int client_fd = accept(server_fd, NULL, NULL);
        if (client_fd < 0)
        {
            perror("Accept error");
            continue;
        }

        char buffer[1024];
        memset(buffer, 0, sizeof(buffer));

        while (1)
        {
            ssize_t bytes_recv = recv(client_fd, buffer, sizeof(buffer), 0);
            if (bytes_recv == 0)
            {
                break;
            }
            else if (bytes_recv < 0)
            {
                perror("Client error");
                break;
            }
            else if (bytes_recv > 0)
            {
                ssize_t bytes_send = send(client_fd, buffer, bytes_recv, 0);
                if (bytes_send < 0)
                {
                    perror("send() error");
                    break;
                } // here in the future I should add the case for partial sending
            }
        }

        close(client_fd);
    }

    return 0;
}