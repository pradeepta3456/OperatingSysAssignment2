#define _POSIX_C_SOURCE 200809L

#include "task4/protocol.h"

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#endif
#include <pthread.h>
#ifndef _WIN32
#include <signal.h>
#endif
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct {
    int total_connections;
    int active_connections;
    int authenticated_clients;
    pthread_mutex_t mutex;
} server_stats_t;

typedef struct {
    socket_handle_t client_fd;
    struct sockaddr_in address;
    server_stats_t *stats;
} client_args_t;

static server_stats_t stats = {0, 0, 0, PTHREAD_MUTEX_INITIALIZER};

static int authenticate_command(const char *line) {
    return strcmp(line, "AUTH student password123") == 0 || strcmp(line, "AUTH admin adminpass123") == 0;
}

static void stats_increment(server_stats_t *server_stats, int total, int active, int authenticated) {
    pthread_mutex_lock(&server_stats->mutex);
    server_stats->total_connections += total;
    server_stats->active_connections += active;
    server_stats->authenticated_clients += authenticated;
    pthread_mutex_unlock(&server_stats->mutex);
}

static void *handle_client(void *arg) {
    client_args_t *client = (client_args_t *)arg;
    socket_handle_t fd = client->client_fd;
    int authenticated = 0;
    char line[PROTOCOL_BUFFER];
    char response[PROTOCOL_BUFFER];

    send_line(fd, "OK WELCOME");
    while (read_line(fd, line, sizeof(line)) > 0) {
        if (strlen(line) > 240) {
            send_line(fd, "ERR MESSAGE_TOO_LONG");
            continue;
        }
        if (starts_with(line, "AUTH ")) {
            if (authenticate_command(line)) {
                authenticated = 1;
                stats_increment(client->stats, 0, 0, 1);
                send_line(fd, "OK AUTHENTICATED");
            } else {
                send_line(fd, "ERR AUTH_FAILED");
            }
        } else if (strcmp(line, "PING") == 0) {
            send_line(fd, "OK PONG");
        } else if (starts_with(line, "ECHO ")) {
            if (!authenticated) {
                send_line(fd, "ERR AUTH_REQUIRED");
            } else {
                snprintf(response, sizeof(response), "OK ECHO %s", line + 5);
                send_line(fd, response);
            }
        } else if (strcmp(line, "TIME") == 0) {
            if (!authenticated) {
                send_line(fd, "ERR AUTH_REQUIRED");
            } else {
                time_t now = time(NULL);
                snprintf(response, sizeof(response), "OK TIME %ld", (long)now);
                send_line(fd, response);
            }
        } else if (strcmp(line, "STATS") == 0) {
            if (!authenticated) {
                send_line(fd, "ERR AUTH_REQUIRED");
            } else {
                pthread_mutex_lock(&client->stats->mutex);
                snprintf(response, sizeof(response), "OK STATS total=%d active=%d authenticated=%d",
                         client->stats->total_connections,
                         client->stats->active_connections,
                         client->stats->authenticated_clients);
                pthread_mutex_unlock(&client->stats->mutex);
                send_line(fd, response);
            }
        } else if (strcmp(line, "QUIT") == 0) {
            send_line(fd, "OK BYE");
            break;
        } else {
            send_line(fd, "ERR UNKNOWN_COMMAND");
        }
    }

    close_socket(fd);
    stats_increment(client->stats, 0, -1, 0);
    free(client);
    return NULL;
}

int main(int argc, char **argv) {
#ifndef _WIN32
    signal(SIGPIPE, SIG_IGN);
#endif
    int port = argc > 1 ? atoi(argv[1]) : 5050;
    if (network_startup() != 0) {
        fprintf(stderr, "network startup failed\n");
        return EXIT_FAILURE;
    }
    socket_handle_t server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == (socket_handle_t)-1) {
        perror("socket");
        network_cleanup();
        return EXIT_FAILURE;
    }
    int opt = 1;
#ifdef _WIN32
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, (const char *)&opt, sizeof(opt));
#else
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
#endif

    struct sockaddr_in address;
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons((uint16_t)port);

    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("bind");
        close_socket(server_fd);
        network_cleanup();
        return EXIT_FAILURE;
    }
    if (listen(server_fd, 16) < 0) {
        perror("listen");
        close_socket(server_fd);
        network_cleanup();
        return EXIT_FAILURE;
    }
    printf("server_listening=0.0.0.0:%d\n", port);
    fflush(stdout);

    while (1) {
        client_args_t *client = calloc(1, sizeof(*client));
        int length = sizeof(client->address);
        client->client_fd = accept(server_fd, (struct sockaddr *)&client->address, &length);
        if (client->client_fd == (socket_handle_t)-1) {
            free(client);
            perror("accept");
            continue;
        }
        client->stats = &stats;
        stats_increment(&stats, 1, 1, 0);
        pthread_t thread;
        pthread_create(&thread, NULL, handle_client, client);
        pthread_detach(thread);
    }
}
