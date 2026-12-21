#include "angle.h"
#include <math.h>

#define TWO_PI 6.28318530718f

float angle_wrap_rad(float angle_rad)
{
    if (angle_rad >= 0 && angle_rad < TWO_PI) {
        return angle_rad;
    }
    float ans = fmodf(angle_rad, TWO_PI);
    if (ans < 0) {
        ans += TWO_PI;
        if (ans == TWO_PI) {
            return 0.0f;
        }
    }
    return ans;
}