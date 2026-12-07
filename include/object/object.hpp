#pragma once

#include <raylib.h>
#include "camera.hpp"

class object {
public:
    object() {}
    virtual ~object() = default;

    virtual void update(float dt) {}
    virtual void set_pose(const Vector3& position, float yaw_deg) {
        (void)position;
        (void)yaw_deg;
    }
    virtual void translate(const Vector3& delta) { (void)delta; }
    virtual void on_warp_start() {}
    virtual void on_warp_progress(float progress, const Vector3& player_position,
                                  const Vector3& forward) {
        (void)progress;
        (void)player_position;
        (void)forward;
    }
    virtual void set_preview_scale(float scale) { (void)scale; }

    // Observer velocity for objects painted on the sky (they must apply the
    // same aberration/beaming the skybox pass does, or their edge will show).
    virtual void set_sky_velocity(const Vector3& velocity) { (void)velocity; }
    void set_visible(bool visible) { visible_ = visible; }
    bool visible() const { return visible_; }
    virtual void draw(const camera_3d& cam, int window_height) const {}
    virtual Vector2 draw_flare(const camera_3d& cam, int rt_width, int rt_height, int window_height) const { return Vector2 { -1.0f, -1.0f }; }
    virtual bool is_flare_source() const { return false; }
    virtual Vector3 flare_position(const Vector3& camera_position) const {
        (void)camera_position;
        return Vector3 { 0.0f, 0.0f, 0.0f };
    }
    virtual bool blocks_line(const Vector3& from, const Vector3& to) const { return false; }

    // Half extents of the hull in its own lightly scaled frame, centred on the
    // object position. Used to size the shield shell around a model.
    virtual bool hull_half_extents(Vector3& half_extents) const {
        (void)half_extents;
        return false;
    }

private:
    bool visible_ = true;
};
