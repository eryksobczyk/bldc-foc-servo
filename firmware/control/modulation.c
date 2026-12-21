#include "modulation.h"
#include <math.h>

#define TWO_PI_OVER_3 2.09439510f

modulation_duty_t modulation_sine(float angle_rad, float amplitude)
{
    if (isnan(amplitude) != 0) {
        amplitude = 0.0f;
    } else if (amplitude < 0.0f) {
        amplitude = 0.0f;
    } else if (amplitude > 1.0f) {
        amplitude = 1.0f;
    }
    modulation_duty_t duty_uvw = {0};
    duty_uvw.u = 0.5f + 0.5f * amplitude * sinf(angle_rad);
    duty_uvw.v = 0.5f + 0.5f * amplitude * sinf(angle_rad - TWO_PI_OVER_3);
    duty_uvw.w = 0.5f + 0.5f * amplitude * sinf(angle_rad + TWO_PI_OVER_3);
    return duty_uvw;
}
