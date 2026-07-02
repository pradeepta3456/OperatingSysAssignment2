#ifndef TASK4_PROTOCOL_H
#define TASK4_PROTOCOL_H

#include <stddef.h>

#define PROTOCOL_BUFFER 512

#ifdef _WIN32
#include <winsock2.h>
typedef SOCKET socket_handle_t;
#else
typedef int socket_handle_t;
#endif

int network_startup(void);
void network_cleanup(void);
void close_socket(socket_handle_t fd);
int send_line(socket_handle_t fd, const char *line);
int read_line(socket_handle_t fd, char *buffer, size_t size);
int starts_with(const char *text, const char *prefix);

#endif
