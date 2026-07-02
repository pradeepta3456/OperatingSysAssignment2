#include "task4/protocol.h"

#include <string.h>
#ifdef _WIN32
#include <winsock2.h>
#else
#include <sys/socket.h>
#include <unistd.h>
#endif

int network_startup(void) {
#ifdef _WIN32
    WSADATA data;
    return WSAStartup(MAKEWORD(2, 2), &data);
#else
    return 0;
#endif
}

void network_cleanup(void) {
#ifdef _WIN32
    WSACleanup();
#endif
}

void close_socket(socket_handle_t fd) {
#ifdef _WIN32
    closesocket(fd);
#else
    close(fd);
#endif
}

int send_line(socket_handle_t fd, const char *line) {
    size_t len = strlen(line);
    if (send(fd, line, (int)len, 0) < 0) {
        return -1;
    }
    return send(fd, "\n", 1, 0) < 0 ? -1 : 0;
}

int read_line(socket_handle_t fd, char *buffer, size_t size) {
    size_t used = 0;
    while (used + 1 < size) {
        char ch;
        ssize_t received = recv(fd, &ch, 1, 0);
        if (received <= 0) {
            return (int)received;
        }
        if (ch == '\n') {
            break;
        }
        buffer[used++] = ch;
    }
    buffer[used] = '\0';
    return (int)used;
}

int starts_with(const char *text, const char *prefix) {
    return strncmp(text, prefix, strlen(prefix)) == 0;
}
