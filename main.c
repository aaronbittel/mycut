#define _POSIX_C_SOURCE 200809L

#include <stddef.h>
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

bool dynarray_find(DynArray darr, int needle) {
    for (size_t i = 0; i < darr.len; ++i) {
        if (darr.values[i] == needle) return true;
    }
    return false;
}

typedef struct {
    char *filepath;
    DynArray fields;
    char delimiter;
} CmdArgs;

bool parse_field_values(char *arg, DynArray *fields) {
    char *endptr = arg;
    char delimiter = '\0';

    while (true) {
        arg = endptr;
        // conversion may overflow LONG_MAX or exceed INT_MAX.
        long field = strtol(arg, &endptr, 10);
        if (endptr == arg) {
            fprintf(stderr, "ERROR: invalid field value '%s'\n", arg);
            return false;
        }
        if (field <= 0) {
            fprintf(stderr, "ERROR: field must be greater than 0 '%s'\n", arg);
            return false;
        }
        dynarray_push(fields, (int)field);

        if (*endptr == '\0') return true;

        if (delimiter == '\0') {
            if (*endptr == ',') {
                delimiter = ',';
            } else if (*endptr == ' ') {
                delimiter = ' ';
            } else {
                printf("ERROR: invalid delimiter '%s'\n", arg);
                return false;
            }
        }

        if (*endptr != delimiter) {
            printf("ERROR: expected delimiter '%c'\n", delimiter);
        }
        endptr++;
    }
}

bool parse_args(const char *program, int argc, char **argv, CmdArgs *args) {
    bool field_list_specified = false;
    bool input_specified = false;

    int j = 1;
    while (j < argc) {
        if (strncmp(argv[j], "-f", 2) == 0) {
            if (field_list_specified) {
                fprintf(stderr, "ERROR: only one field list may be specified\n");
                return false;
            }
            field_list_specified = true;

            if (strlen(argv[j]) > 2) {
                if (!parse_field_values(argv[j]+2, &args->fields)) {
                    return false;
                }
                j++;
            } else {
                j++;
                if (argv[j] == NULL) {
                    fprintf(stderr, "ERROR: missing field list after -f\n");
                    return false;
                }
                if (!parse_field_values(argv[j], &args->fields)) {
                    return false;
                }
                j++;
            }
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
            if (!input_specified) {
                input_specified = true;
                if (strcmp(argv[j], "-") != 0) {
                    args->filepath = argv[j];
                }
                j++;
                continue;
            }

            if (argv[j][0] == '-' && argv[j][1] != '\0') {
                fprintf(stderr, "ERROR: unknown flag '%s'\n", argv[j]);
            } else {
                fprintf(stderr,
                        "ERROR: only one file input is supported: '%s' "
                        "(already selected: '%s')\n",
                        argv[j], args->filepath == NULL ? "stdin" : args->filepath);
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

    return true;
}

int main(int argc, char **argv) {
    const char *program = argv[0];

    CmdArgs args = { .delimiter = '\t' };

    if (!parse_args(program, argc, argv, &args)) return 1;
    if (!cmdargs_is_valid(args)) return 1;

    FILE *stream = args.filepath == NULL ? stdin : fopen(args.filepath, "r");
    if (stream == NULL) {
        fprintf(stderr, "ERROR: could not open '%s': %s\n",
                args.filepath, strerror(errno));
        return 1;
    }

    char *line = NULL;
    size_t cap = 0;
    ssize_t line_length = 0;
    while ((line_length = getline(&line, &cap, stream)) != -1) {
        if (line_length > 0 && line[line_length - 1] == '\n') {
            line[line_length - 1] = '\0';
        }
        char *token = strtok(line, &args.delimiter);
        bool print_delim = false;
        for (int f = 1; token != NULL; ++f) {
            if (dynarray_find(args.fields, f)) {
                if (print_delim) {
                    printf("%c", args.delimiter);
                }
                print_delim = true;
                printf("%s", token);
            }
            token = strtok(NULL, &args.delimiter);
        }
        printf("\n");
    }

    free(line);
    if (args.filepath != NULL) {
        fclose(stream);
    }
    return 0;
}

void print_usage(const char *program) {
    fprintf(stderr, "Usage: %s [OPTIONS] <file>\n", program);
    fprintf(stderr, "OPTIONS:\n");
    fprintf(stderr, "  -f<list>    Select fields (e.g. -f1,2,3 or -f \"1 2 3\")\n");
    fprintf(stderr, "  -d<c>       Use character <c> as delimiter (e.g. -d,; default: '\\t')\n");
    fprintf(stderr, "  -h, --help  Display this help message\n");
}
