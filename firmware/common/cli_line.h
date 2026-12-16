#ifndef CLI_LINE_H
#define CLI_LINE_H

#include <stdbool.h>
#include <stddef.h>

#define CLI_LINE_MAX 64U

typedef enum {
    CLI_LINE_IGNORED,  // nothing to echo
    CLI_LINE_ADDED,    // echo the char
    CLI_LINE_ERASED,   // echo "\b \b"
    CLI_LINE_READY,    // line complete, buf lasts until next call
    CLI_LINE_TOO_LONG, // line ended but was too long, discarded
} cli_line_event_t;

typedef struct {
    char buf[CLI_LINE_MAX + 1];
    size_t len;
    bool overflow;
    bool last_was_cr;
} cli_line_t;

void cli_line_reset(cli_line_t *line);
cli_line_event_t cli_line_feed(cli_line_t *line, char c);

#endif /* CLI_LINE_H */