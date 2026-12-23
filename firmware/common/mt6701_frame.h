#ifndef MT6701_FRAME_H
#define MT6701_FRAME_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint16_t angle_raw;
    uint8_t status;
    bool crc_ok;
} mt6701_frame_t;

uint8_t mt6701_crc6(uint32_t data18);
void mt6701_frame_decode(uint16_t word0, uint16_t word1, mt6701_frame_t *frame);

#endif