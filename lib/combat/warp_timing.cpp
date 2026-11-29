#include "combat/warp_timing.hpp"

#include <raymath.h>

namespace warp_timing {

float smooth01(float value) {
    value = Clamp(value, 0.0f, 1.0f);
    return value * value * (3.0f - 2.0f * value);
}

float speed_shape(float elapsed, const profile& p) {
    const float duration = total(p);
    if (elapsed <= 0.0f || elapsed >= duration) {
        return 0.0f;
    }
    if (elapsed < p.accel) {
        return smooth01(elapsed / p.accel);
    }
    if (elapsed < p.accel + p.cruise) {
        return 1.0f;
    }
    const float u = (elapsed - p.accel - p.cruise) / p.decel;
    return 1.0f - smooth01(u);
}

float progress(float elapsed, const profile& p) {
    if (elapsed <= 0.0f) {
        return 0.0f;
    }
    const float duration = total(p);
    if (elapsed >= duration) {
        return 1.0f;
    }
    const float area = speed_area(p);
    if (elapsed < p.accel) {
        const float u = elapsed / p.accel;
        const float u2 = u * u;
        return p.accel * (u2 * u - 0.5f * u2 * u2) / area;
    }
    if (elapsed < p.accel + p.cruise) {
        return (p.accel * 0.5f + (elapsed - p.accel)) / area;
    }
    const float u = (elapsed - p.accel - p.cruise) / p.decel;
    const float speed_integral = u - u * u * u + 0.5f * u * u * u * u;
    return (p.accel * 0.5f + p.cruise
        + p.decel * speed_integral) / area;
}

}
