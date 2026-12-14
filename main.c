#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <stdlib.h>
#include <sys/types.h>
#include <stdbool.h>
#include <assert.h>

#define DBG(fmt, var) fprintf(stderr, #var " = " fmt "\n", (var))

void print_usage(const char *program);

typedef struct {
    int *values;
    size_t len;
    size_t cap;
} DynArray;

void dynarray_push(DynArray *darr, int value) {
    if (darr->len == darr->cap) {
        size_t new_cap = darr->cap == 0 ? 8 : darr->cap * 2;
        int *new_values = realloc(darr->values, new_cap*sizeof(*darr->values));
        if (new_values == NULL) {
            perror("realloc");
            return;
        }
        darr->values = new_values;
        darr->cap = new_cap;
    }

    darr->values[darr->len++] = value;
}

typedef struct {
    char *filepath;
    DynArray fields;
    char delimiter;
} CmdArgs;

bool parse_args(const char *program, int argc, char **argv, CmdArgs *args) {
    int j = 1;
    while (j < argc) {
        if (strncmp(argv[j], "-f", 2) == 0) {
            const char *arg = argv[j]+2;
            char *endptr = NULL;
            // conversion may overflow LONG_MAX or exceed INT_MAX.
            long field = strtol(arg, &endptr, 10);
            if (endptr == arg) {
                fprintf(stderr, "ERROR: missing field value '%s'\n", argv[j]);
                return false;
            }
            if (*endptr != '\0') {
                fprintf(stderr, "ERROR: invald field '%s'\n", argv[j]);
                return false;
            }
            if (field <= 0) {
                fprintf(stderr, "ERROR: field must be greater than 0 '%s'\n", argv[j]);
                return false;
            }
            dynarray_push(&args->fields, (int)field);
            j++;
        } else if (strncmp(argv[j], "-d", 2) == 0) {
            const char *arg = argv[j]+2;
            if (arg[0] == '\0' || arg[1] != '\0') {
                fprintf(stderr, "ERROR: delimiter must be one character: '%s'\n", argv[j]);
                return false;
            }
            args->delimiter = arg[0];
            j++;
        } else if (strcmp(argv[j], "--help") == 0 || strcmp(argv[j], "-h") == 0) {
            print_usage(program);
            return false;
        } else {
            if (args->filepath == NULL) {
                args->filepath = argv[j];
                j++;
                continue;
            }

            if (argv[j][0] == '-') {
                fprintf(stderr, "ERROR: unknown flag '%s'\n", argv[j]);
            } else {
                fprintf(stderr, "ERROR: only one file input is supported: '%s'\n", argv[j]);
            }
            print_usage(program);
            return false;
        }
    }

    return true;
}

bool cmdargs_is_valid(CmdArgs cmdArgs) {
    if (cmdArgs.fields.len == 0) {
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
        int field = args.fields.values[0];
        for (; i < field && token != NULL; ++i) {
            token = strtok(NULL, &args.delimiter);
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

void print_usage(const char *program) {
    fprintf(stderr, "Usage: %s [OPTIONS] <file>\n", program);
    fprintf(stderr, "OPTIONS:\n");
    fprintf(stderr, "  -f<n>       Select field <n> (e.g. -f2)\n");
    fprintf(stderr, "  -d<c>       Use character <c> as delimiter (e.g. -d,; default: '\\t')\n");
    fprintf(stderr, "  -h, --help  Display this help message\n");
}
