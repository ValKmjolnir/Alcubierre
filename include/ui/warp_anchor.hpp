#pragma once

#include <raylib.h>

#include "scenes/scene_id.hpp"

class camera_3d;

class warp_anchor {
public:
    warp_anchor(Vector3 position, const char* name, scene_id destination,
                Color color = { 0, 221, 255, 220 },
                float display_distance_ly = 0.0f);

    void draw(const camera_3d& camera, int width, int height,
              const Vector3& player_position) const;
    bool hit_test(const camera_3d& camera, int width, int height,
                  Vector2 point) const;
    Vector3 position() const { return position_; }
    void set_position(const Vector3& position) { position_ = position; }
    scene_id destination() const { return destination_; }

private:
    Vector3 position_;
    const char* name_;
    scene_id destination_;
    Color color_;
    float display_distance_ly_ = 0.0f;
};
