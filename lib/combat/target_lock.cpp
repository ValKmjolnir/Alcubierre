#include "combat/target_lock.hpp"

#include <cmath>

namespace {

constexpr float kReferenceScan = 620.0f;
constexpr float kReferenceSignature = 40.0f;
constexpr float kBaseSeconds = 2.5f;

float clamp_seconds(float seconds) {
    if (seconds < target_lock::kMinAcquireSeconds) {
        return target_lock::kMinAcquireSeconds;
    }
    if (seconds > target_lock::kMaxAcquireSeconds) {
        return target_lock::kMaxAcquireSeconds;
    }
    return seconds;
}

}

float target_lock_seconds(float scan_resolution, float signature_radius) {
    const float scan = scan_resolution > 1.0f ? scan_resolution : 1.0f;
    const float sig = signature_radius > 1.0f ? signature_radius : 1.0f;
    const float scan_factor = kReferenceScan / scan;
    const float sig_factor = sqrtf(kReferenceSignature / sig);
    return clamp_seconds(kBaseSeconds * scan_factor * sig_factor);
}

void target_lock::reset() {
    elapsed_ = 0.0f;
    locked_ = false;
}

void target_lock::set_duration(float seconds) {
    duration_ = clamp_seconds(seconds);
    elapsed_ = 0.0f;
    locked_ = false;
}

void target_lock::update(float dt) {
    if (locked_) {
        return;
    }

    elapsed_ += dt;
    if (elapsed_ >= duration_) {
        elapsed_ = duration_;
        locked_ = true;
    }
}

float target_lock::progress() const {
    if (locked_) {
        return 1.0f;
    }
    return duration_ > 0.0f ? elapsed_ / duration_ : 0.0f;
}
