#ifndef CLI_ARGS_H
#define CLI_ARGS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define CLI_ARGS_MAX 8U

// Splits line in place (separators become '\0').
// Fills at most max_args pointers, returns the total number of words found.
size_t cli_args_split(char *line, char *argv[], size_t max_args);
bool cli_args_to_u32(const char *text, uint32_t min, uint32_t max, uint32_t *out);

#endif /* CLI_ARGS_H */