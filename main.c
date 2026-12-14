#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <stdlib.h>
#include <sys/types.h>
#include <stdbool.h>

#define DBG(fmt, var) fprintf(stderr, #var " = " fmt "\n", (var))

void print_usage(const char *program);

typedef struct {
    char *filepath;
    int field;
    char delimiter;
} CmdArgs;

bool parse_args(const char *program, int argc, char **argv, CmdArgs *cmdArgs) {
    int j = 1;
    while (j < argc) {
        if (strncmp(argv[j], "-f", 2) == 0) {
            const char *arg = argv[j]+2;
            char *endptr = NULL;
            // conversion may overflow LONG_MAX or exceed INT_MAX.
            cmdArgs->field = (int)strtol(arg, &endptr, 10);
            if (endptr == arg) {
                fprintf(stderr, "ERROR: missing field value '%s'\n", argv[j]);
                return false;
            }
            if (*endptr != '\0') {
                fprintf(stderr, "ERROR: invald field '%s'\n", argv[j]);
                return false;
            }
            if (cmdArgs->field <= 0) {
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
            cmdArgs->delimiter = arg[0];
            j++;
        } else {
            if (cmdArgs->filepath == NULL) {
                cmdArgs->filepath = argv[j];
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

bool cmdargs_is_valid(CmdArgs cmdArgs) {
    if (cmdArgs.field == 0) {
        fprintf(stderr, "ERROR: field must be specified\n");
        return false;
    }

    if (cmdArgs.filepath == NULL) {
        fprintf(stderr, "ERROR: filepath must be specified\n");
        return false;
    }

    return true;
}

int main(int argc, char **argv) {
    const char *program = argv[0];

    if (argc < 3) {
        print_usage(program);
        return 1;
    }

    CmdArgs args = { .delimiter = '\t' };

    if (!parse_args(program, argc, argv, &args)) return 1;
    if (!cmdargs_is_valid(args)) return 1;

    FILE *stream = fopen(args.filepath, "r");
    if (stream == NULL) {
        fprintf(stderr, "ERROR: could not open '%s': %s\n",
                args.filepath, strerror(errno));
        return 1;
    }

    char *line = NULL;
    size_t cap = 0;
    ssize_t line_length = 0;
    while ((line_length = getline(&line, &cap, stream)) != -1) {
        line[line_length-1] = '\0'; // remove newline
        char *token = strtok(line, &args.delimiter);
        int i = 1;
        for (; i < args.field && token != NULL; ++i) {
            token = strtok(NULL, &args.delimiter);
        }
        if (i == args.field && token != NULL) {
            printf("%s", token);
        }
        printf("\n");
    }

    free(line);
    fclose(stream);
    return 0;
}

void print_usage(const char *program) {
    fprintf(stderr, "Usage: %s [OPTIONS] <file>\n", program);
    fprintf(stderr, "OPTIONS:\n");
    fprintf(stderr, "  -f<n>  Select field <n> (e.g. -f2)\n");
    fprintf(stderr, "  -d<c>  Use character <c> as delimiter (e.g. -d,; default: '\\t')\n");
}
