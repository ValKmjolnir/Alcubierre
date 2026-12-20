#pragma once

#include <raylib.h>

#include <array>

class camera_3d;

// One ship's shield shell: a unit sphere scaled to the hull half extents. It
// stays invisible until it is hit; each hit stores a direction on the unit
// sphere and the fragment shader paints a fading hex lattice around it.
class shield_bubble {
public:
    shield_bubble();
    ~shield_bubble();

    shield_bubble(const shield_bubble&) = delete;
    shield_bubble& operator=(const shield_bubble&) = delete;

    // Padding is applied here, so callers pass the bare hull half extents.
    void set_half_extents(const Vector3& half_extents);
    void hit(const Vector3& world_point, const Vector3& ship_position,
             float yaw_deg, float strength);
    void update(float dt);
    bool active() const;
    const Vector3& radii() const { return radii_; }
    void draw(const camera_3d& cam, const Vector3& position, float yaw_deg,
              float preview_scale) const;

private:
    struct hit_slot {
        Vector3 dir { 0.0f, 0.0f, 1.0f };
        float age = 1.0f;
        float strength = 1.0f;
    };

    static constexpr int kHitSlots = 8;
    static constexpr float kHitLifetime = 0.9f;
    static constexpr float kRadiusPadding = 1.55f;

    std::array<hit_slot, kHitSlots> hits_ {};
    int next_slot_ = 0;
    Vector3 radii_ { 1.0f, 1.0f, 1.0f };
    float cell_size_ = 0.55f;

    Mesh mesh_ {};
    Shader shader_ {};
    Material material_ {};
    MaterialMap maps_[12] {};
    Texture2D blank_ {};
    bool loaded_ = false;

    int loc_hit_dir_ = -1;
    int loc_hit_age_ = -1;
    int loc_hit_strength_ = -1;
    int loc_hit_count_ = -1;
    int loc_shield_color_ = -1;
    int loc_shield_radii_ = -1;
    int loc_cell_size_ = -1;
    int loc_view_pos_ = -1;
};
