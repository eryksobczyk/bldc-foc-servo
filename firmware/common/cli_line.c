#include "cli_line.h"
#include <stdbool.h>

cli_line_event_t cli_line_feed(cli_line_t *line, char c)
{
    if (c == 0x7F || c == 0x08) {
        if (line->len == 0) {
            line->last_was_cr = false;
            return CLI_LINE_IGNORED;
        }
        if (line->overflow) {
            line->overflow = false;
        }
        line->len--;
        line->last_was_cr = false;
        return CLI_LINE_ERASED;
    }

    if (c == '\r' || c == '\n') {
        if (line->overflow) {
            line->len = 0;
            line->overflow = false;
            if (c == '\r') {
                line->last_was_cr = true;
            }
            return CLI_LINE_TOO_LONG;
        }
        if (c == '\n' && line->last_was_cr) {
            line->last_was_cr = false;
            return CLI_LINE_IGNORED;
        }
        if (c == '\r') {
            line->last_was_cr = true;
        }
        line->buf[line->len] = '\0';
        line->len = 0;
        return CLI_LINE_READY;
    }
    if (c >= 0x20 && c <= 0x7E) {
        if (line->len + 1 < sizeof line->buf) {
            line->buf[line->len] = c;
            line->len++;
            line->last_was_cr = false;
            return CLI_LINE_ADDED;
        } else {
            line->overflow = true;
            return CLI_LINE_IGNORED;
        }
    }
    line->last_was_cr = false;
    return CLI_LINE_IGNORED;
}

void cli_line_reset(cli_line_t *line)
{
    line->len = 0;
    line->overflow = false;
    line->last_was_cr = false;
}