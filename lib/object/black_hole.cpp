#include "object/black_hole.hpp"

#include <rlgl.h>

#include <cmath>

#include "rendering/skybox.hpp"
#include "utils/game_config.hpp"
#include "utils/shader_manager.hpp"

namespace {

constexpr float kDrawDistance = 20000.0f;
constexpr int kSkyboxTextureUnit = 1;
constexpr float kDiskInclinationDeg = 80.0f;

// Build the disk normal from the view direction so the accretion disk always
// reads as an open ellipse instead of collapsing to a line as the player turns.
Vector3 disk_normal_for(const Vector3& direction) {
    const Vector3 world_up { 0.0f, 1.0f, 0.0f };
    Vector3 tangent = Vector3Subtract(
        world_up, Vector3Scale(direction, Vector3DotProduct(world_up, direction)));
    if (Vector3Length(tangent) < 0.001f) {
        tangent = Vector3 { 1.0f, 0.0f, 0.0f };
    }
    tangent = Vector3Normalize(tangent);

    const float c = cosf(kDiskInclinationDeg * DEG2RAD);
    const float s = sinf(kDiskInclinationDeg * DEG2RAD);
    return Vector3Normalize(Vector3Subtract(
        Vector3Scale(direction, c), Vector3Scale(tangent, s)));
}

}

black_hole::black_hole(const Vector3& direction)
    : directional_light(
        Vector3Negate(Vector3Normalize(direction)),
        { 1.0f, 0.62f, 0.34f },
        3.0f)
    , object()
    , sky_direction_(Vector3Normalize(direction))
    , disk_normal_(disk_normal_for(Vector3Normalize(direction))) {
    auto shader_res = shader_manager::instance().load("black_hole.vs", "black_hole.fs");
    shader_ = shader_res.shader;

    Image blank = GenImageColor(1, 1, WHITE);
    blank_ = LoadTextureFromImage(blank);
    UnloadImage(blank);

    loc_camera_pos_ = GetShaderLocation(shader_, "cameraPos");
    loc_hole_dir_ = GetShaderLocation(shader_, "holeDir");
    loc_disk_normal_ = GetShaderLocation(shader_, "diskNormal");
    loc_disk_tint_ = GetShaderLocation(shader_, "diskTint");
    loc_shadow_angle_ = GetShaderLocation(shader_, "shadowAngle");
    loc_quad_half_angle_ = GetShaderLocation(shader_, "quadHalfAngle");
    loc_time_ = GetShaderLocation(shader_, "time");
    loc_skybox_ = GetShaderLocation(shader_, "skybox");
    loc_opacity_ = GetShaderLocation(shader_, "opacity");
    loc_velocity_ = GetShaderLocation(shader_, "velocity");
    loc_sub_steps_ = GetShaderLocation(shader_, "subSteps");
}

black_hole::~black_hole() {
    if (blank_.id > 0) {
        UnloadTexture(blank_);
    }
}

void black_hole::set_preview_scale(float scale) {
    preview_scale_ = Clamp(scale, 0.0f, 1.0f);
}

void black_hole::set_sky_direction(const Vector3& direction) {
    sky_direction_ = Vector3Normalize(direction);
    disk_normal_ = disk_normal_for(sky_direction_);
    directional_light::set_direction(Vector3Negate(sky_direction_));
}

void black_hole::set_sky_velocity(const Vector3& velocity) {
    sky_velocity_ = velocity;
}

void black_hole::draw(const camera_3d& cam, int window_height) const {
    (void)window_height;

    if (shader_.id == 0 || blank_.id == 0 || preview_scale_ <= 0.001f) {
        return;
    }

    const Vector3 anchor = Vector3Add(
        cam.position(), Vector3Scale(sky_direction_, kDrawDistance));
    const float size = 2.0f * kDrawDistance * tanf(quad_half_angle_);

    const Vector3 cam_pos = cam.position();
    const float camera_pos[3] = { cam_pos.x, cam_pos.y, cam_pos.z };
    const float hole_dir[3] = {
        sky_direction_.x, sky_direction_.y, sky_direction_.z
    };
    const float disk_normal[3] = {
        disk_normal_.x, disk_normal_.y, disk_normal_.z
    };
    const Vector3 tint = color();
    const float disk_tint[3] = { tint.x, tint.y, tint.z };
    const float elapsed = static_cast<float>(GetTime());
    const int skybox_unit = kSkyboxTextureUnit;
    const float velocity[3] = {
        sky_velocity_.x, sky_velocity_.y, sky_velocity_.z
    };
    const int sub_steps = game_config::singleton().get_black_hole_quality();

    SetShaderValue(shader_, loc_camera_pos_, camera_pos, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, loc_hole_dir_, hole_dir, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, loc_disk_normal_, disk_normal, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, loc_disk_tint_, disk_tint, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, loc_shadow_angle_, &shadow_angle_, SHADER_UNIFORM_FLOAT);
    SetShaderValue(shader_, loc_quad_half_angle_, &quad_half_angle_,
                   SHADER_UNIFORM_FLOAT);
    SetShaderValue(shader_, loc_time_, &elapsed, SHADER_UNIFORM_FLOAT);
    SetShaderValue(shader_, loc_skybox_, &skybox_unit, SHADER_UNIFORM_INT);
    SetShaderValue(shader_, loc_opacity_, &preview_scale_, SHADER_UNIFORM_FLOAT);
    SetShaderValue(shader_, loc_velocity_, velocity, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, loc_sub_steps_, &sub_steps, SHADER_UNIFORM_INT);

    rlDisableDepthTest();
    rlDisableDepthMask();

    BeginShaderMode(shader_);
    rlActiveTextureSlot(kSkyboxTextureUnit);
    rlEnableTextureCubemap(skybox::shared_cubemap().id);
    rlActiveTextureSlot(0);
    DrawBillboard(cam.get_camera(), blank_, anchor, size, WHITE);
    EndShaderMode();

    rlActiveTextureSlot(kSkyboxTextureUnit);
    rlDisableTextureCubemap();
    rlActiveTextureSlot(0);

    rlDrawRenderBatchActive();
    rlEnableDepthMask();
    rlEnableDepthTest();
}
