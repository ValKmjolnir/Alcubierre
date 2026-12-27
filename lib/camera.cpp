#include <raylib.h>
#include <raymath.h>

#include "camera.hpp"
#include "utils/game_config.hpp"

namespace {

constexpr float kZoomStep = 1.15f;

}

camera_3d::camera_3d() {
    camera_.position = { 5.0f, 5.0f, 5.0f };
    camera_.target = { 0.0f, 0.0f, 0.0f };
    camera_.up = { 0.0f, 1.0f, 0.0f };
    camera_.fovy = 45.0f;
    camera_.projection = CAMERA_PERSPECTIVE;
}

camera_3d::camera_3d(const Vector3& position, const Vector3& target, const Vector3& up, float fovy) {
    camera_.position = position;
    camera_.target = target;
    camera_.up = up;
    camera_.fovy = fovy;
    camera_.projection = CAMERA_PERSPECTIVE;
}

Vector3 camera_3d::forward() const {
    return Vector3Normalize(Vector3Subtract(camera_.target, camera_.position));
}

void camera_3d::set_orbit(float distance, float yaw, float pitch) {
    distance_ = distance;
    yaw_ = yaw;
    pitch_ = pitch;
    zoom_velocity_ = 0.0f;
    initialized_ = true;
}

void camera_3d::zoom_notches(float notches) {
    if (notches == 0.0f) {
        return;
    }
    const int inertia = game_config::singleton().get_camera_inertia();
    if (inertia <= 0) {
        distance_ *= powf(kZoomStep, -notches);
        zoom_velocity_ = 0.0f;
        return;
    }
    zoom_velocity_ += -notches * logf(kZoomStep) * float(inertia);
}

void camera_3d::set_orbit_limits(float min_distance, float max_distance,
                                 float min_pitch, float max_pitch) {
    min_distance_ = min_distance;
    max_distance_ = max_distance;
    min_pitch_ = min_pitch;
    max_pitch_ = max_pitch;
}

void camera_3d::reset_drag_history() {
    drag_head_ = 0;
    drag_count_ = 0;
    drag_dt_sum_ = 0.0f;
    drag_yaw_sum_ = 0.0f;
    drag_pitch_sum_ = 0.0f;
}

void camera_3d::update(float dt, bool accept_mouse) {
    // lazy initialization
    if (!initialized_) {
        Vector3 offset = Vector3Subtract(camera_.position, camera_.target);
        distance_ = Vector3Length(offset);
        yaw_ = atan2f(offset.x, offset.z);
        float horizontal = sqrtf(offset.x * offset.x + offset.z * offset.z);
        pitch_ = atan2f(offset.y, horizontal);
        initialized_ = true;
    }

    if (!accept_mouse) {
        // UI owns the mouse: no drag, no glide, and drop any velocity so
        // the camera does not keep spinning under a menu.
        yaw_velocity_ = 0.0f;
        pitch_velocity_ = 0.0f;
        zoom_velocity_ = 0.0f;
        reset_drag_history();
    } else if (IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
        Vector2 delta = GetMouseDelta();
        const float rotate_speed = 0.003f * dt * 120.0f;
        const float dead_zone = 1.0f;

        float dyaw = -delta.x * rotate_speed;
        float dpitch = 0.0f;
        if (fabsf(delta.y) > dead_zone) {
            dpitch = delta.y * rotate_speed;
        }

        yaw_ += dyaw;
        pitch_ += dpitch;

        // Remember angular velocity so releasing the drag coasts onward.
        // Average over a sliding time window so a slow final frame does not
        // wipe out the flick.
        if (dt > 0.0f) {
            if (drag_count_ == kDragSampleCapacity) {
                const drag_sample& oldest = drag_samples_[drag_head_];
                drag_dt_sum_ -= oldest.dt;
                drag_yaw_sum_ -= oldest.dyaw;
                drag_pitch_sum_ -= oldest.dpitch;
                drag_count_--;
            }
            drag_samples_[drag_head_] = { dt, dyaw, dpitch };
            drag_head_ = (drag_head_ + 1) % kDragSampleCapacity;
            drag_count_++;
            drag_dt_sum_ += dt;
            drag_yaw_sum_ += dyaw;
            drag_pitch_sum_ += dpitch;

            while (drag_count_ > 1 && drag_dt_sum_ > drag_window_) {
                const int oldest_index =
                    (drag_head_ - drag_count_ + kDragSampleCapacity)
                    % kDragSampleCapacity;
                const drag_sample& oldest = drag_samples_[oldest_index];
                drag_dt_sum_ -= oldest.dt;
                drag_yaw_sum_ -= oldest.dyaw;
                drag_pitch_sum_ -= oldest.dpitch;
                drag_count_--;
            }

            yaw_velocity_ = drag_yaw_sum_ / drag_dt_sum_;
            pitch_velocity_ = drag_pitch_sum_ / drag_dt_sum_;
        }
    } else if (dt > 0.0f) {
        // First frame after release: the window has served its purpose.
        if (drag_count_ > 0) {
            reset_drag_history();
        }
        // Inertia: keep rotating at the release velocity with exponential damping.
        const int inertia = game_config::singleton().get_camera_inertia();
        if (inertia <= 0) {
            yaw_velocity_ = 0.0f;
            pitch_velocity_ = 0.0f;
        } else {
            yaw_ += yaw_velocity_ * dt;
            pitch_ += pitch_velocity_ * dt;

            const float decay = expf(-float(inertia) * dt);
            yaw_velocity_ *= decay;
            pitch_velocity_ *= decay;
            if (fabsf(yaw_velocity_) < inertia_stop_) {
                yaw_velocity_ = 0.0f;
            }
            if (fabsf(pitch_velocity_) < inertia_stop_) {
                pitch_velocity_ = 0.0f;
            }
        }
    }

    if (pitch_ <= min_pitch_ || pitch_ >= max_pitch_) {
        pitch_velocity_ = 0.0f;
    }
    pitch_ = Clamp(pitch_, min_pitch_, max_pitch_);

    float wheel = accept_mouse ? GetMouseWheelMove() : 0.0f;
    if (wheel != 0.0f) {
        zoom_notches(wheel);
    }
    const int inertia = game_config::singleton().get_camera_inertia();
    if (inertia <= 0) {
        zoom_velocity_ = 0.0f;
    } else if (accept_mouse && zoom_velocity_ != 0.0f && dt > 0.0f) {
        distance_ *= expf(zoom_velocity_ * dt);
        zoom_velocity_ *= expf(-float(inertia) * dt);
        if (fabsf(zoom_velocity_) < inertia_stop_) {
            zoom_velocity_ = 0.0f;
        }
    }
    if ((distance_ <= min_distance_ && zoom_velocity_ < 0.0f)
        || (distance_ >= max_distance_ && zoom_velocity_ > 0.0f)) {
        zoom_velocity_ = 0.0f;
    }
    distance_ = Clamp(distance_, min_distance_, max_distance_);

    camera_.position.x = camera_.target.x + distance_ * cosf(pitch_) * sinf(yaw_);
    camera_.position.y = camera_.target.y + distance_ * sinf(pitch_);
    camera_.position.z = camera_.target.z + distance_ * cosf(pitch_) * cosf(yaw_);
}
