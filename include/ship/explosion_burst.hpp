#pragma once

#include <raylib.h>

class camera_3d;

// One ship's detonation: a quad in a random plane whose shader expands a noisy
// flame front outward until only an expanding ring is left.
class explosion_burst {
public:
    explosion_burst();
    ~explosion_burst();

    explosion_burst(const explosion_burst&) = delete;
    explosion_burst& operator=(const explosion_burst&) = delete;

    bool loaded() const { return loaded_; }

    // progress runs 0 -> 1 over the burst; radius is the quad half size.
    void draw(const camera_3d& cam, const Vector3& center, float radius,
              float progress, unsigned int seed) const;

private:
    Mesh mesh_ {};
    Shader shader_ {};
    Material material_ {};
    bool loaded_ = false;

    int loc_position_ = -1;
    int loc_plane_u_ = -1;
    int loc_plane_v_ = -1;
    int loc_radius_ = -1;
    int loc_progress_ = -1;
    int loc_seed_ = -1;
    int loc_intensity_ = -1;
};
