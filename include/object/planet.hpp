#pragma once

#include <raylib.h>
#include <raymath.h>

#include "object/object.hpp"

struct planet_style {
    Color albedo { 110, 140, 165, 255 };
    Color atmosphere { 0, 0, 0, 0 };
    Color sun_color { 255, 255, 255, 255 };
    const char* texture = nullptr;
    float rim_strength = 0.8f;
    float day_seconds = 0.0f;
    float axial_tilt_degrees = 0.0f;
    float ring_inner_radius = 0.0f;
    float ring_outer_radius = 0.0f;
    Color ring_color { 224, 204, 168, 255 };
};

class planet : public object {
public:
    planet(const Vector3& position, const Vector3& sun_direction, float radius,
           const planet_style& style);
    ~planet() override;

    void update(float dt) override;
    void translate(const Vector3& delta) override;
    void on_warp_start() override;
    void on_warp_progress(float progress, const Vector3& player_position,
                          const Vector3& forward) override;
    void set_preview_scale(float scale) override;
    void draw(const camera_3d& cam, int window_height) const override;

private:
    Vector3 position_ {};
    Vector3 sun_direction_ { 0.0f, 0.0f, 1.0f };
    float radius_ = 1.0f;
    Vector3 albedo_ { 1.0f, 1.0f, 1.0f };
    Vector3 sun_color_ { 1.0f, 1.0f, 1.0f };
    Vector3 atmosphere_color_ { 0.6f, 0.7f, 0.8f };
    Vector3 ambient_ { 0.16f, 0.18f, 0.21f };
    float rim_strength_ = 0.8f;
    float day_seconds_ = 0.0f;
    float spin_time_ = 0.0f;
    float axial_tilt_degrees_ = 0.0f;
    float ring_inner_radius_ = 0.0f;
    float ring_outer_radius_ = 0.0f;
    Vector3 ring_color_ { 1.0f, 1.0f, 1.0f };
    float draw_scale_ = 1.0f;
    float preview_scale_ = 1.0f;
    Vector3 warp_retreat_origin_ {};
    Vector3 warp_retreat_direction_ {};
    Vector3 warp_retreat_offset_ {};
    float warp_retreat_distance_ = 0.0f;
    bool warp_retreat_started_ = false;

    Mesh mesh_ {};
    Texture2D texture_ {};
    Shader shader_ {};
    Material material_ {};
    MaterialMap maps_[8] {};

    Mesh ring_mesh_ {};
    Shader ring_shader_ {};
    Material ring_material_ {};
    MaterialMap ring_maps_[8] {};

    int loc_sun_direction_ = -1;
    int loc_sun_color_ = -1;
    int loc_albedo_ = -1;
    int loc_atmosphere_color_ = -1;
    int loc_ambient_ = -1;
    int loc_camera_position_ = -1;
    int loc_rim_strength_ = -1;

    int loc_ring_center_ = -1;
    int loc_ring_radius_ = -1;
    int loc_ring_inner_ = -1;
    int loc_ring_outer_ = -1;
    int loc_ring_color_ = -1;
    int loc_ring_sun_direction_ = -1;
    int loc_ring_sun_color_ = -1;

    bool loaded_ = false;
    bool ring_mesh_ready_ = false;
    bool ring_loaded_ = false;
};
