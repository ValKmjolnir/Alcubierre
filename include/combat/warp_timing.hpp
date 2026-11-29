#pragma once

namespace warp_timing {

constexpr float kAccelSeconds = 1.3f;
constexpr float kCruiseSeconds = 3.6f;
constexpr float kDecelSeconds = 1.3f;
constexpr float kSpoolSeconds =
    kAccelSeconds + kCruiseSeconds + kDecelSeconds;
constexpr float kSpeedArea =
    kAccelSeconds * 0.5f + kCruiseSeconds + kDecelSeconds * 0.5f;

struct profile {
    float accel;
    float cruise;
    float decel;
};

constexpr profile kDefault { kAccelSeconds, kCruiseSeconds, kDecelSeconds };

constexpr float total(const profile& p) {
    return p.accel + p.cruise + p.decel;
}

constexpr float speed_area(const profile& p) {
    return p.accel * 0.5f + p.cruise + p.decel * 0.5f;
}

float smooth01(float value);
float speed_shape(float elapsed, const profile& p = kDefault);
float progress(float elapsed, const profile& p = kDefault);

}
