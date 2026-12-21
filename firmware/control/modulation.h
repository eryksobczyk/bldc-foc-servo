#ifndef MODULATION_H
#define MODULATION_H

typedef struct {
    float u;
    float v;
    float w;
} modulation_duty_t;

modulation_duty_t modulation_sine(float angle_rad, float amplitude);

#endif /* MODULATION_H */