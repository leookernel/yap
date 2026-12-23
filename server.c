#include <netinet/in.h>
#include <stdio.h>
#include <string.h>
#include <signal.h>
#include <sys/socket.h>
#include <unistd.h>
#include <poll.h>

#define PORT 8080
#define MAX_CLIENTS 10
#define GREET_ASK "What's the name?\n"

struct clientInfo
{
    char username[40];
    int hasUsername;
};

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

    struct pollfd fds[MAX_CLIENTS];
    struct clientInfo clients[MAX_CLIENTS];
    memset(clients, 0, sizeof(clients));
    memset(fds, 0, sizeof(fds));

    fds[0].fd = server_fd;
    fds[0].events = POLLIN;
    int nfds = 1;

    printf("Escuchando en puerto %d\n", PORT);

    while (1)
    {
        int activity = poll(fds, nfds, -1);
        if (activity < 0)
        {
            perror("Poll error");
            break;
        }

        if (fds[0].revents & POLLIN)
        {
            int client_fd = accept(server_fd, NULL, NULL);
            if (client_fd < 0)
            {
                perror("Accept error");
            }
            else if (nfds < MAX_CLIENTS)
            {
                memset(&clients[nfds], 0, sizeof(clients[nfds]));
                ssize_t bytes = send(client_fd, GREET_ASK, strlen(GREET_ASK), 0);
                if (bytes < 0)
                {
                    perror("Send error");
                }

                fds[nfds].fd = client_fd;
                fds[nfds].events = POLLIN;
                fds[nfds].revents = 0;
                nfds++;

                printf("New client connected (fd=%d). Total connected: %d\n", client_fd, nfds - 1);
            }
            else
            {
                printf("Server full, rejecting client.\n");
                close(client_fd);
            }
        }

        for (int i = 1; i < nfds; i++)
        {
            int disconnect = 0;

            if (fds[i].revents == 0)
            {
                continue;
            }

            if (fds[i].revents & (POLLIN | POLLHUP | POLLERR))
            {
                char buffer[1024];
                ssize_t bytes = recv(fds[i].fd, buffer, sizeof(buffer) - 1, 0);

                if (bytes > 0)
                {

                    if (clients[i].hasUsername == 0)
                    {
                        while (bytes > 0 && (buffer[bytes - 1] == '\n' || buffer[bytes - 1] == '\r'))
                        {
                            bytes--;
                        }

                        if (bytes == 0)
                        {
                            ssize_t bytes2 = send(fds[i].fd, GREET_ASK, strlen(GREET_ASK), 0);
                            if (bytes2 < 0)
                            {
                                perror("Send error");
                            }
                        }
                        else
                        {
                            buffer[bytes] = '\0';
                            snprintf(clients[i].username, sizeof(clients[i].username), "%s", buffer);
                            clients[i].hasUsername = 1;
                        }
                    }
                    else
                    {

                        while (bytes > 0 && (buffer[bytes - 1] == '\n' || buffer[bytes - 1] == '\r' || buffer[bytes - 1] == ' '))
                        {
                            bytes--;
                        }

                        if (bytes > 0)
                        {
                            // preparing text before loop
                            buffer[bytes] = '\0';
                            char out[1070];
                            int len = snprintf(out, sizeof(out), "%s: %s\n", clients[i].username, buffer);

                            if (len >= 0)
                            {
                                for (int j = 1; j < nfds; j++)
                                {
                                    if (j == i || clients[j].hasUsername == 0)
                                    {
                                        continue;
                                    }

                                    ssize_t bytes_send = send(fds[j].fd, out, len, 0);
                                    if (bytes_send < 0)
                                    {
                                        perror("Send error");
                                    }
                                }
                            }
                            else
                            {
                                fprintf(stderr, "snprintf error\n");
                            }
                        }
                    }

                    /*
                    ssize_t bytes_send = send(fds[i].fd, buffer, bytes, 0);
                    if (bytes_send < 0)
                    {
                        perror("Send error");
                        disconnect = 1;
                    }
                    */
                }
                else if (bytes == 0)
                {
                    printf("Client (fd=%d) disconnected.\n", fds[i].fd);
                    disconnect = 1;
                }
                else
                {
                    perror("Recv error");
                    disconnect = 1;
                }

                if (disconnect)
                {
                    close(fds[i].fd);
                    fds[i] = fds[nfds - 1];
                    nfds--;
                    i--;
                }
            }
        }
    }

    return 0;
}