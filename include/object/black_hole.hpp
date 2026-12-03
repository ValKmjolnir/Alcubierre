#pragma once

#include <raylib.h>
#include <raymath.h>

#include "camera.hpp"
#include "light_base.hpp"
#include "object/object.hpp"

class black_hole: public directional_light, public object {
public:
    explicit black_hole(const Vector3& direction);
    ~black_hole() override;

    black_hole(const black_hole&) = delete;
    black_hole& operator=(const black_hole&) = delete;

    Vector3 sky_direction() const { return sky_direction_; }

    void draw(const camera_3d& cam, int window_height) const override;

private:
    Vector3 sky_direction_ {};
    Vector3 disk_normal_ {};
    float shadow_angle_ = 0.055f;
    float quad_half_angle_ = 0.36f;

    Shader shader_ {};
    Texture2D blank_ {};
    int loc_camera_pos_ = -1;
    int loc_hole_dir_ = -1;
    int loc_disk_normal_ = -1;
    int loc_shadow_angle_ = -1;
    int loc_quad_half_angle_ = -1;
    int loc_time_ = -1;
    int loc_skybox_ = -1;
};
