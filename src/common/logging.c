#include "common/logging.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

FILE *open_log_file(const char *path) {
    FILE *file = fopen(path, "w");
    if (file == NULL) {
        fprintf(stderr, "failed to open log file %s: %s\n", path, strerror(errno));
        exit(EXIT_FAILURE);
    }
    return file;
}

void print_line(FILE *stream, const char *message) {
    fprintf(stream, "%s\n", message);
}
