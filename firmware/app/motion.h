#ifndef MOTION_H
#define MOTION_H

#include <stdbool.h>

#define MOTION_OL_AMPLITUDE_MAX 0.3f

typedef struct {
    bool active;
    float freq_el_hz;
    float amplitude;
} motion_ol_cmd_t;

void motion_init(void);
void motion_ol_set(const motion_ol_cmd_t *cmd);
void motion_ol_get(motion_ol_cmd_t *cmd);

#endif /* MOTION_H */