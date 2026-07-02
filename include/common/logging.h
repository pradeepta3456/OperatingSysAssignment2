#ifndef COMMON_LOGGING_H
#define COMMON_LOGGING_H

#include <stdio.h>

FILE *open_log_file(const char *path);
void print_line(FILE *stream, const char *message);

#endif
