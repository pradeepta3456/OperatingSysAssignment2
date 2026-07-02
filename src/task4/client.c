#include "task4/protocol.h"

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#endif
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static void exchange(socket_handle_t fd, const char *command) {
    char buffer[PROTOCOL_BUFFER];
    send_line(fd, command);
    if (read_line(fd, buffer, sizeof(buffer)) > 0) {
        printf("request=%s\nresponse=%s\n", command, buffer);
    }
}

int main(int argc, char **argv) {
    const char *host = argc > 1 ? argv[1] : "127.0.0.1";
    int port = argc > 2 ? atoi(argv[2]) : 5050;
    if (network_startup() != 0) {
        fprintf(stderr, "network startup failed\n");
        return EXIT_FAILURE;
    }
    socket_handle_t fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd == (socket_handle_t)-1) {
        perror("socket");
        network_cleanup();
        return EXIT_FAILURE;
    }

    struct sockaddr_in address;
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_port = htons((uint16_t)port);
    if (inet_pton(AF_INET, host, &address.sin_addr) != 1) {
        fprintf(stderr, "invalid host: %s\n", host);
        close_socket(fd);
        network_cleanup();
        return EXIT_FAILURE;
    }
    if (connect(fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("connect");
        close_socket(fd);
        network_cleanup();
        return EXIT_FAILURE;
    }

    char buffer[PROTOCOL_BUFFER];
    read_line(fd, buffer, sizeof(buffer));
    printf("welcome=%s\n", buffer);

    if (argc > 3 && strcmp(argv[3], "demo") == 0) {
        exchange(fd, "AUTH student password123");
        exchange(fd, "PING");
        exchange(fd, "ECHO Operating systems IPC demo");
        exchange(fd, "TIME");
        exchange(fd, "STATS");
        exchange(fd, "QUIT");
    } else {
        while (fgets(buffer, sizeof(buffer), stdin) != NULL) {
            buffer[strcspn(buffer, "\n")] = '\0';
            exchange(fd, buffer);
            if (strcmp(buffer, "QUIT") == 0) {
                break;
            }
        }
    }
    close_socket(fd);
    network_cleanup();
    return EXIT_SUCCESS;
}
