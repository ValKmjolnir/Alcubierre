#pragma once

#include <raylib.h>

#include "scenes/scene_id.hpp"

class ship;
class warp_renderer;

class warp_driver {
public:
    enum class event {
        none,
        started,
        jump,
        finished
    };

    void reset();

    static Vector3 corridor_end_position(const Vector3& player, const Vector3& anchor);

    bool start_alignment(const ship& player, const Vector3& anchor,
                         bool warp_after, scene_id destination);
    event update(float dt, ship& player, warp_renderer& warp);
    void begin_arrival(ship& player, warp_renderer& warp);

    bool active() const { return stage_ != stage::idle; }
    bool spooling() const { return stage_ == stage::spooling; }
    scene_id destination() const { return destination_; }
    float spool_acceleration() const;
    float travel_progress() const;
    float tunnel_amount() const;
    float destination_reveal() const;
    float tunnel_time() const { return stage_time_; }

private:
    enum class stage {
        idle,
        spooling,
        arriving
    };

    bool begin_warp(ship& player, warp_renderer& warp);

    bool aligning_ = false;
    bool warp_after_alignment_ = false;
    float align_target_yaw_ = 0.0f;
    Vector3 anchor_ {};

    stage stage_ = stage::idle;
    float stage_time_ = 0.0f;
    Vector3 start_position_ {};
    Vector3 end_position_ {};
    scene_id destination_ = scene_id::fleet;
};
