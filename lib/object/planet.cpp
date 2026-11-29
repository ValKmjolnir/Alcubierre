#include "object/planet.hpp"

#include <raymath.h>

#include <cmath>

#include "utils/shader_manager.hpp"

namespace {

constexpr float kWarpRetreatDistanceFactor = 0.8f;
constexpr float kWarpRetreatHideThreshold = 0.999f;

Vector3 to_unit_color(const Color& color) {
    return Vector3 {
        color.r / 255.0f,
        color.g / 255.0f,
        color.b / 255.0f
    };
}

} // namespace

planet::planet(const Vector3& position, const Vector3& sun_direction, float radius,
               const planet_style& style)
    : position_(position)
    , sun_direction_(Vector3Normalize(sun_direction))
    , radius_(radius)
    , albedo_(to_unit_color(style.albedo))
    , sun_color_(to_unit_color(style.sun_color))
    , rim_strength_(style.rim_strength)
    , day_seconds_(style.day_seconds)
    , axial_tilt_degrees_(style.axial_tilt_degrees) {
    if (style.atmosphere.a == 0) {
        atmosphere_color_ = Vector3Lerp(
            albedo_, Vector3 { 1.0f, 1.0f, 1.0f }, 0.55f);
    } else {
        atmosphere_color_ = to_unit_color(style.atmosphere);
    }

    if (style.texture != nullptr) {
        texture_ = LoadTexture(style.texture);
    }

    if (texture_.id == 0) {
        Image white = GenImageColor(1, 1, WHITE);
        texture_ = LoadTextureFromImage(white);
        UnloadImage(white);
    }

    SetTextureFilter(texture_, TEXTURE_FILTER_BILINEAR);

    mesh_ = GenMeshSphere(radius_, 48, 96);

    auto result = shader_manager::instance().load("planet.vs", "planet.fs");
    shader_ = result.shader;
    loaded_ = result.success;

    if (!loaded_) {
        return;
    }

    material_ = {};
    material_.shader = shader_;
    material_.maps = maps_;
    maps_[MATERIAL_MAP_DIFFUSE].texture = texture_;

    loc_sun_direction_ = GetShaderLocation(shader_, "sunDirection");
    loc_sun_color_ = GetShaderLocation(shader_, "sunColor");
    loc_albedo_ = GetShaderLocation(shader_, "albedo");
    loc_atmosphere_color_ = GetShaderLocation(shader_, "atmosphereColor");
    loc_ambient_ = GetShaderLocation(shader_, "ambient");
    loc_camera_position_ = GetShaderLocation(shader_, "cameraPosition");
    loc_rim_strength_ = GetShaderLocation(shader_, "rimStrength");
}

planet::~planet() {
    if (loaded_) {
        UnloadMesh(mesh_);
    }
    if (texture_.id != 0) {
        UnloadTexture(texture_);
    }
}

void planet::update(float dt) {
    spin_time_ += dt;
}

void planet::translate(const Vector3& delta) {
    position_ = Vector3Add(position_, delta);
}

void planet::on_warp_start() {
    preview_scale_ = 1.0f;

    if (warp_retreat_started_) {
        position_ = Vector3Subtract(position_, warp_retreat_offset_);
        draw_scale_ = 1.0f;
        warp_retreat_started_ = false;
        warp_retreat_offset_ = {};
    }

    set_visible(true);
}

void planet::set_preview_scale(float scale) {
    preview_scale_ = Clamp(scale, 0.0f, 1.0f);
    set_visible(preview_scale_ > 0.001f);
}

void planet::on_warp_progress(float progress, const Vector3& player_position,
                              const Vector3& forward) {
    if (!warp_retreat_started_) {
        warp_retreat_origin_ = position_;
        warp_retreat_direction_ = Vector3Negate(forward);
        warp_retreat_distance_ = Vector3Distance(position_, player_position)
            * kWarpRetreatDistanceFactor;
        warp_retreat_started_ = true;
    }

    const float t = Clamp(progress, 0.0f, 1.0f);
    warp_retreat_offset_ = Vector3Scale(
        warp_retreat_direction_, warp_retreat_distance_ * t);
    position_ = Vector3Add(warp_retreat_origin_, warp_retreat_offset_);
    draw_scale_ = 1.0f - t;

    if (t >= kWarpRetreatHideThreshold) {
        set_visible(false);
    }
}

void planet::draw(const camera_3d& cam, int window_height) const {
    (void)window_height;

    if (!loaded_) {
        return;
    }

    const Vector3 camera_position = cam.position();

    SetShaderValue(shader_, loc_sun_direction_, &sun_direction_, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, loc_sun_color_, &sun_color_, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, loc_albedo_, &albedo_, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, loc_atmosphere_color_, &atmosphere_color_, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, loc_ambient_, &ambient_, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, loc_camera_position_, &camera_position, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, loc_rim_strength_, &rim_strength_, SHADER_UNIFORM_FLOAT);

    float spin = 0.0f;
    if (day_seconds_ > 0.0f) {
        spin = 2.0f * PI * spin_time_ / day_seconds_;
    }

    const float scale = draw_scale_ * preview_scale_;
    Matrix transform = MatrixScale(scale, scale, scale);
    transform = MatrixMultiply(transform, MatrixRotateZ(spin));
    transform = MatrixMultiply(
        transform, MatrixRotateX((axial_tilt_degrees_ - 90.0f) * DEG2RAD));
    transform = MatrixMultiply(
        transform, MatrixTranslate(position_.x, position_.y, position_.z));

    DrawMesh(mesh_, material_, transform);
}
