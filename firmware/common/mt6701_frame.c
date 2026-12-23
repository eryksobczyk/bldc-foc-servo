#include "mt6701_frame.h"
#include <stdbool.h>
#include <stdint.h>

uint8_t mt6701_crc6(uint32_t data18)
{
    uint8_t crc = 0;
    for (int i = 17; i >= 0; i--) {
        uint32_t diff = ((data18 >> i) & 1) ^ ((crc >> 5) & 0x1);
        if (diff == 1) {
            crc = (crc << 1) & 0x3F;
            crc = crc ^ 0x3;
        } else {
            crc = (crc << 1) & 0x3F;
        }
    }
    return crc;
}

void mt6701_frame_decode(uint16_t word0, uint16_t word1, mt6701_frame_t *frame)
{
    uint32_t raw = ((uint32_t)word0 << 16) | word1;
    uint32_t raw_angle = (raw >> 17) & 0x3FFF;
    uint32_t raw_status = (raw >> 13) & 0xF;
    uint32_t raw_crc = (raw >> 7) & 0x3F;
    uint8_t crc_check = mt6701_crc6((raw >> 13) & 0x3FFFF);
    frame->angle_raw = (uint16_t)raw_angle;
    frame->status = (uint8_t)raw_status;
    if (raw_crc == crc_check) {
        frame->crc_ok = true;
    } else {
        frame->crc_ok = false;
    }
}