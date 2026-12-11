#pragma once

#include <raylib.h>

class camera_3d;

// One ship's detonation: a flipbook fireball billboard plus a ring in a random
// plane that expands outward until it fades.
class explosion_burst {
public:
    explosion_burst();
    ~explosion_burst();

    explosion_burst(const explosion_burst&) = delete;
    explosion_burst& operator=(const explosion_burst&) = delete;

    bool loaded() const { return loaded_; }

    // progress runs 0 -> 1 over the burst; radius is the shockwave quad half size.
    void draw(const camera_3d& cam, const Vector3& center, float radius,
              float progress, unsigned int seed) const;

private:
    Mesh mesh_ {};
    Shader shader_ {};
    Material material_ {};
    bool loaded_ = false;

    Shader fire_shader_ {};
    Material fire_material_ {};
    bool fire_loaded_ = false;

    int loc_position_ = -1;
    int loc_plane_u_ = -1;
    int loc_plane_v_ = -1;
    int loc_radius_ = -1;
    int loc_progress_ = -1;
    int loc_seed_ = -1;
    int loc_intensity_ = -1;

    int loc_fire_position_ = -1;
    int loc_fire_plane_u_ = -1;
    int loc_fire_plane_v_ = -1;
    int loc_fire_radius_ = -1;
    int loc_fire_frame_ = -1;
    int loc_fire_frames_ = -1;
    int loc_fire_tiles_ = -1;
    int loc_fire_inset_ = -1;
    int loc_fire_intensity_ = -1;
    int loc_fire_opacity_ = -1;
};
