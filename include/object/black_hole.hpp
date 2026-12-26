#pragma once

#include <raylib.h>
#include <raymath.h>

#include "camera.hpp"
#include "light_base.hpp"
#include "object/object.hpp"

struct black_hole_render_quality {
    int sub_steps = 4;
    int max_steps = 40;
    int slab_samples = 3;
    float rt_scale = 1.0f;
};

black_hole_render_quality black_hole_quality_for_config();

class black_hole: public directional_light, public object {
public:
    explicit black_hole(const Vector3& direction);
    ~black_hole() override;

    black_hole(const black_hole&) = delete;
    black_hole& operator=(const black_hole&) = delete;

    Vector3 sky_direction() const { return sky_direction_; }
    void set_sky_direction(const Vector3& direction);

    void draw(const camera_3d& cam, int window_height) const override;
    void set_preview_scale(float scale) override;
    void set_sky_velocity(const Vector3& velocity) override;

    void render_prepass(const camera_3d& cam, int width, int height,
                        float clip_near, float clip_far, int max_steps,
                        int sub_steps, int slab_samples);
    void draw_prepass_overlay() const;
    bool prepass_active() const { return prepass_active_; }
    void disable_prepass() { prepass_active_ = false; }

private:
    void draw_hole(const camera_3d& cam, int max_steps, int sub_steps,
                   int slab_samples) const;
    void ensure_blit_resources();

    Vector3 sky_direction_ {};
    Vector3 disk_normal_ {};
    Vector3 sky_velocity_ {};
    float shadow_angle_ = 0.075f;
    float quad_half_angle_ = 0.62f;
    float preview_scale_ = 1.0f;

    Shader shader_ {};
    Texture2D blank_ {};
    int loc_camera_pos_ = -1;
    int loc_hole_dir_ = -1;
    int loc_disk_normal_ = -1;
    int loc_disk_tint_ = -1;
    int loc_shadow_angle_ = -1;
    int loc_quad_half_angle_ = -1;
    int loc_time_ = -1;
    int loc_skybox_ = -1;
    int loc_opacity_ = -1;
    int loc_velocity_ = -1;
    int loc_sub_steps_ = -1;
    int loc_max_steps_ = -1;
    int loc_slab_samples_ = -1;

    bool prepass_active_ = false;
    RenderTexture2D prepass_rt_ {};
    int prepass_width_ = 0;
    int prepass_height_ = 0;
    Shader blit_shader_ {};
    Material blit_material_ {};
    MaterialMap blit_maps_[8] {};
    Mesh blit_mesh_ {};
    bool blit_ready_ = false;
};
