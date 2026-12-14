#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <stdlib.h>
#include <sys/types.h>
#include <stdbool.h>

#define DBG(fmt, var) fprintf(stderr, #var " = " fmt "\n", (var))

void print_usage(const char *program) {
    fprintf(stderr, "Usage: %s [OPTIONS] <file>\n", program);
    fprintf(stderr, "OPTIONS:\n");
    fprintf(stderr, "  -f<n>  Select field <n> (e.g. -f2)\n");
    fprintf(stderr, "  -d<c>  Use character <c> as delimiter (e.g. -d,; default: '\\t')\n");
}

bool parse_args(const char *program, int argc, char **argv, char **filepath, long *field, char *delimiter) {
    int j = 1;
    while (j < argc) {
        if (strncmp(argv[j], "-f", 2) == 0) {
            const char *arg = argv[j]+2;
            char *endptr = NULL;
            *field = strtol(arg, &endptr, 10);
            if (endptr == arg) {
                fprintf(stderr, "ERROR: missing field value '%s'\n", argv[j]);
                return false;
            }
            if (*endptr != '\0') {
                fprintf(stderr, "ERROR: invald field '%s'\n", argv[j]);
                return false;
            }
            if (*field <= 0) {
                fprintf(stderr, "ERROR: field must be greater than 0 '%s'\n", argv[j]);
                return false;
            }
            j++;
        } else if (strncmp(argv[j], "-d", 2) == 0) {
            const char *arg = argv[j]+2;
            if (arg[0] == '\0' || arg[1] != '\0') {
                fprintf(stderr, "ERROR: delimiter must be one character: '%s'\n", argv[j]);
                return false;
            }
            *delimiter = arg[0];
            j++;
        } else {
            if (*filepath == NULL) {
                *filepath = argv[j];
                j++;
                continue;
            }

            fprintf(stderr, "ERROR: unknown flag '%s'\n", argv[j]);
            print_usage(program);
            return false;
        }
    }

    return true;
}

int main(int argc, char **argv) {
    const char *program = argv[0];

    if (argc < 3) {
        print_usage(program);
        return 1;
    }

    long field = 0;
    char delimiter = '\t';
    char *filepath = NULL;

    if (!parse_args(program, argc, argv, &filepath, &field, &delimiter)) {
        return 1;
    }

    if (field == 0) {
        fprintf(stderr, "ERROR: field must be specified\n");
        return 1;
    }

    if (filepath == NULL) {
        fprintf(stderr, "ERROR: filepath must be specified\n");
        return 1;
    }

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
        char *token = strtok(line, &delimiter);
        long i = 1;
        for (; i < field && token != NULL; ++i) {
            token = strtok(NULL, &delimiter);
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
