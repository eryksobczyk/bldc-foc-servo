#include "cli_args.h"
#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

size_t cli_args_split(char *line, char **argv, size_t max_args)
{
    bool in_word = false;
    size_t args = 0;
    for (size_t i = 0; line[i] != '\0'; i++) {
        if (!in_word && (line[i] != ' ' && line[i] != '\t')) {
            in_word = true;
            if (args < max_args) {
                *(argv + args) = &line[i];
            }
            args++;
        } else {
            if (in_word && (line[i] == ' ' || line[i] == '\t')) {
                in_word = false;
                line[i] = '\0';
            }
        }
    }
    return args;
}

bool cli_args_to_u32(const char *text, uint32_t min, uint32_t max, uint32_t *out)
{
    if (text[0] == '-' || text[0] == '\0') {
        return false;
    }
    char *end_ptr;
    errno = 0;
    unsigned long number = strtoul(text, &end_ptr, 10);
    if (errno == ERANGE) {
        return false;
    }
    if (*end_ptr == '\0') {
        if (number >= min && number <= max) {
            *out = (uint32_t)number;
            return true;
        }
        return false;
    }
    return false;
}