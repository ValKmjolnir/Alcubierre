#pragma once

#include <raylib.h>

class camera_3d {
private:
    Camera3D camera_;

    float distance_;
    float yaw_;
    float pitch_;
    float min_distance_ = 8.0f;
    float max_distance_ = 6000.0f;
    float min_pitch_ = -1.5f;
    float max_pitch_ = 1.5f;
    bool initialized_ = false;

    // Orbit inertia (rad/s): tracked while dragging, decays after release.
    // The decay rate (1/s) comes from game_config::get_camera_inertia().
    float yaw_velocity_ = 0.0f;
    float pitch_velocity_ = 0.0f;
    float inertia_stop_ = 0.05f;        // rad/s below which velocity is zeroed
    // Zoom inertia (log-distance per second): wheel notches feed it, then it
    // decays with the same rate as the orbit velocities.
    float zoom_velocity_ = 0.0f;

    // Sliding window of recent drag frames so the release velocity averages
    // over the last ~100 ms instead of a single (possibly quiet) frame.
    struct drag_sample {
        float dt;
        float dyaw;
        float dpitch;
    };
    static constexpr int kDragSampleCapacity = 32;
    drag_sample drag_samples_[kDragSampleCapacity] {};
    int drag_head_ = 0;                 // next write slot
    int drag_count_ = 0;
    float drag_dt_sum_ = 0.0f;
    float drag_yaw_sum_ = 0.0f;
    float drag_pitch_sum_ = 0.0f;
    float drag_window_ = 0.1f;          // seconds
    void reset_drag_history();

public:
    camera_3d();
    camera_3d(const Vector3& position, const Vector3& target, const Vector3& up, float fovy);

    // Get the underlying raylib Camera3D
    const Camera3D& get_camera() const { return camera_; }
    Camera3D& get_camera() { return camera_; }

    // Camera properties
    Vector3 position() const { return camera_.position; }
    void set_position(const Vector3& pos) { camera_.position = pos; }

    Vector3 target() const { return camera_.target; }
    void set_target(const Vector3& target) { camera_.target = target; }

    Vector3 up() const { return camera_.up; }
    void set_up(const Vector3& up) { camera_.up = up; }

    // Normalised view direction (target - position).
    Vector3 forward() const;

    float fovy() const { return camera_.fovy; }
    void set_fovy(float fovy) { camera_.fovy = fovy; }

    float distance() const { return distance_; }
    float yaw() const { return yaw_; }
    float pitch() const { return pitch_; }
    void set_orbit(float distance, float yaw, float pitch);
    void set_orbit_limits(float min_distance, float max_distance,
                          float min_pitch, float max_pitch);
    // Adds a number of wheel notches to the zoom inertia.
    void zoom_notches(float notches);

    int projection() const { return camera_.projection; }
    void set_projection(int projection) { camera_.projection = projection; }

    // Camera control
    // accept_mouse = false when a menu owns the mouse; yaw/pitch/zoom are skipped
    void update(float dt, bool accept_mouse = true);
};
