#include "cli_args.h"
#include <stdbool.h>
#include <stddef.h>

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