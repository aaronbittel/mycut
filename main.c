#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <stdlib.h>
#include <sys/types.h>

void print_usage(const char *program) {
    fprintf(stderr, "Usage: %s [OPTIONS] <file>\n", program);
    fprintf(stderr, "OPTIONS:\n");
    fprintf(stderr, "    -f<n>: select only this field\n");
}

int main(int argc, char **argv) {
    const char *program = argv[0];

    if (argc < 3) {
        print_usage(program);
        return 1;
    }

    if (strncmp(argv[1], "-f", 2) != 0) {
        fprintf(stderr, "ERROR: unknown flag '%s'\n", argv[1]);
        print_usage(program);
        return 1;
    }

    char *endptr = NULL;
    long field = strtol(argv[1]+2, &endptr, 10);
    if (*endptr != '\0' || field <= 0) {
        fprintf(stderr, "ERROR: invald column '%s'\n", argv[1]);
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
        line[line_length-1] = '\0'; // remove newline
        char *token = strtok(line, "\t");
        long i = 1;
        for (; i < field && token != NULL; ++i) {
            token = strtok(NULL, "\t");
        }
        if (i == field && token != NULL) {
            printf("%s", token);
        }
        printf("\n");
    }

    free(line);
    fclose(stream);
    return 0;
}
