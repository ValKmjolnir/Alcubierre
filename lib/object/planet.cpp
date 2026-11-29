#include "object/planet.hpp"

#include <raymath.h>

#include <cmath>

#include "utils/shader_manager.hpp"

namespace {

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

    GenTextureMipmaps(&texture_);
    SetTextureFilter(texture_, TEXTURE_FILTER_TRILINEAR);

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

    Matrix transform = MatrixRotateX(axial_tilt_degrees_ * DEG2RAD);
    transform = MatrixMultiply(transform, MatrixRotateY(spin));
    transform = MatrixMultiply(
        transform, MatrixTranslate(position_.x, position_.y, position_.z));

    DrawMesh(mesh_, material_, transform);
}
