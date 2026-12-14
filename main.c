#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <stdlib.h>
#include <sys/types.h>

void print_usage(const char *program) {
    fprintf(stderr, "Usage: %s -f2 <file>\n", program);
}

int main(int argc, char **argv) {
    const char *program = argv[0];

    if (argc < 3) {
        print_usage(program);
        return 1;
    }

    if (strncmp(argv[1], "-f2", 3) != 0) {
        fprintf(stderr, "ERROR: unknown flag '%s'\n", argv[1]);
        print_usage(program);
        return 1;
    }

    const char *filepath = argv[2];

    FILE *stream = fopen(filepath, "r");
    if (stream == NULL) {
        fprintf(stderr, "ERROR: could not open '%s': %s\n", filepath, strerror(errno));
        return 1;
    }

    char *line = NULL;
    size_t cap = 0;
    ssize_t line_length = 0;
    while ((line_length = getline(&line, &cap, stream)) != -1) {
        char *token = strtok(line, "\t");
        if (token == NULL) continue;
        token = strtok(NULL, "\t");
        printf("%s\n", token);
    }

    free(line);
    fclose(stream);
    return 0;
}
