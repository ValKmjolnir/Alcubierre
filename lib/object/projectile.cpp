#include <raylib.h>
#include <raymath.h>
#include <rlgl.h>
#include <cmath>

#include "object/projectile.hpp"
#include "utils/material_manager.hpp"
#include "utils/shader_manager.hpp"

namespace {

Mesh make_glow_quad() {
    Mesh mesh = { 0 };
    mesh.vertexCount = 4;
    mesh.triangleCount = 2;
    mesh.vertices = static_cast<float*>(MemAlloc(mesh.vertexCount * 3 * sizeof(float)));
    mesh.normals = static_cast<float*>(MemAlloc(mesh.vertexCount * 3 * sizeof(float)));
    mesh.texcoords = static_cast<float*>(MemAlloc(mesh.vertexCount * 2 * sizeof(float)));
    mesh.indices = static_cast<unsigned short*>(MemAlloc(6 * sizeof(unsigned short)));

    const float pos[4][3] = { { -1.0f, -1.0f, 0.0f }, { 1.0f, -1.0f, 0.0f },
                              { 1.0f, 1.0f, 0.0f }, { -1.0f, 1.0f, 0.0f } };
    const float uv[4][2] = { { 0.0f, 0.0f }, { 1.0f, 0.0f }, { 1.0f, 1.0f }, { 0.0f, 1.0f } };
    const unsigned short idx[6] = { 0, 1, 2, 0, 2, 3 };

    for (int i = 0; i < 4; i++) {
        mesh.vertices[i * 3 + 0] = pos[i][0];
        mesh.vertices[i * 3 + 1] = pos[i][1];
        mesh.vertices[i * 3 + 2] = pos[i][2];
        mesh.normals[i * 3 + 0] = 0.0f;
        mesh.normals[i * 3 + 1] = 0.0f;
        mesh.normals[i * 3 + 2] = 1.0f;
        mesh.texcoords[i * 2 + 0] = uv[i][0];
        mesh.texcoords[i * 2 + 1] = uv[i][1];
    }
    for (int i = 0; i < 6; i++) {
        mesh.indices[i] = idx[i];
    }

    UploadMesh(&mesh, false);
    return mesh;
}

} // namespace

projectile::projectile()
    : object()
    , position_{ 0.0f, 0.0f, 0.0f }
    , velocity_{ 0.0f, 0.0f, 10.0f }
    , color_r_(255)
    , color_g_(100)
    , color_b_(0)
    , color_alpha_(255)
    , radius_(0.15f)
    , intensity_(1.5f)
    , active_(true)
    , lifetime_(2.0f)
    , age_(0.0f)
    , trail_enabled_(true)
    , trail_length_(1.5f)
    , trail_color_r_(255)
    , trail_color_g_(50)
    , trail_color_b_(0)
    , trail_color_alpha_(200)
{
}

projectile::projectile(const Vector3& position, const Vector3& velocity, int r, int g, int b, int alpha)
    : object()
    , position_(position)
    , velocity_(velocity)
    , color_r_(r)
    , color_g_(g)
    , color_b_(b)
    , color_alpha_(alpha)
    , radius_(0.15f)
    , intensity_(1.5f)
    , active_(true)
    , lifetime_(2.0f)
    , age_(0.0f)
    , trail_enabled_(true)
    , trail_length_(1.5f)
    , trail_color_r_(255)
    , trail_color_g_(50)
    , trail_color_b_(0)
    , trail_color_alpha_(200)
{
}

projectile::~projectile() {
    unload_shader();
}

Vector3 projectile::position() const {
    return position_;
}

void projectile::set_position(const Vector3& position) {
    position_ = position;
}

Vector3 projectile::velocity() const {
    return velocity_;
}

void projectile::set_velocity(const Vector3& velocity) {
    velocity_ = velocity;
}

int projectile::color_r() const {
    return color_r_;
}

int projectile::color_g() const {
    return color_g_;
}

int projectile::color_b() const {
    return color_b_;
}

int projectile::color_alpha() const {
    return color_alpha_;
}

void projectile::set_color(int r, int g, int b, int alpha) {
    color_r_ = r;
    color_g_ = g;
    color_b_ = b;
    color_alpha_ = alpha;
}

float projectile::radius() const {
    return radius_;
}

void projectile::set_radius(float radius) {
    radius_ = radius;
}

float projectile::intensity() const {
    return intensity_;
}

void projectile::set_intensity(float intensity) {
    intensity_ = intensity;
}

bool projectile::is_active() const {
    return active_;
}

void projectile::set_active(bool active) {
    active_ = active;
}

float projectile::lifetime() const {
    return lifetime_;
}

void projectile::set_lifetime(float lifetime) {
    lifetime_ = lifetime;
}

float projectile::age() const {
    return age_;
}

void projectile::set_age(float age) {
    age_ = age;
}

bool projectile::is_trail_enabled() const {
    return trail_enabled_;
}

void projectile::set_trail_enabled(bool enabled) {
    trail_enabled_ = enabled;
}

float projectile::trail_length() const {
    return trail_length_;
}

void projectile::set_trail_color(int r, int g, int b, int alpha) {
    trail_color_r_ = r;
    trail_color_g_ = g;
    trail_color_b_ = b;
    trail_color_alpha_ = alpha;
}

void projectile::set_trail_length(float length) {
    trail_length_ = length;
}

void projectile::load_shader(const char* vs_path, const char* fs_path) {
    if (shader_loaded_) {
        unload_shader();
    }

    auto load_res = shader_manager::instance().load(vs_path, fs_path);
    shader_ = load_res.shader;
    shader_loaded_ = load_res.success;
    if (!shader_loaded_) {
        TraceLog(LOG_FATAL, "projectile: Failed to load shader");
        return;
    }

    // Get uniform locations
    loc_mvp = GetShaderLocation(shader_, "mvp");
    loc_color = GetShaderLocation(shader_, "color");
    loc_intensity = GetShaderLocation(shader_, "intensity");
    loc_core_frac = GetShaderLocation(shader_, "coreFrac");
    loc_streak_axis = GetShaderLocation(shader_, "streakAxis");
    loc_side_axis = GetShaderLocation(shader_, "sideAxis");
    loc_half_length = GetShaderLocation(shader_, "halfLength");
    loc_half_width = GetShaderLocation(shader_, "halfWidth");
    loc_position = GetShaderLocation(shader_, "projPosition");
    loc_age = GetShaderLocation(shader_, "projAge");
    loc_lifetime = GetShaderLocation(shader_, "projLifetime");

    glow_mesh_ = make_glow_quad();
    glow_material_ = LoadMaterialDefault();
    glow_material_.shader = shader_;
    glow_ready_ = true;
}

void projectile::unload_shader() {
    if (glow_ready_) {
        safe_unload_material(glow_material_);
        UnloadMesh(glow_mesh_);
        glow_ready_ = false;
    }
    if (shader_loaded_) {
        shader_loaded_ = false;
    }
}

bool projectile::is_shader_loaded() const {
    return shader_loaded_;
}

int projectile::calculate_age_alpha() const {
    if (age_ >= lifetime_) {
        return 0;
    }

    // Fade out in the last 20% of lifetime
    const float fade_start = lifetime_ * 0.8f;
    if (age_ > fade_start) {
        const float fade_factor = 1.0f - (age_ - fade_start) / (lifetime_ - fade_start);
        return static_cast<int>(color_alpha_ * fade_factor);
    }

    return color_alpha_;
}

void projectile::update(float dt) {
    if (!active_) {
        if (auto_respawn_) {
            position_ = respawn_point_;
            active_ = true;
            age_ = 0.0f;
        }
        return;
    }

    position_ = Vector3Add(position_, Vector3Scale(velocity_, dt));
    age_ += dt;

    if (age_ >= lifetime_) {
        active_ = false;
    }
}

void projectile::set_auto_respawn(const Vector3& point) {
    respawn_point_ = point;
    auto_respawn_ = true;
}

void projectile::draw(const camera_3d& cam, int window_height) const {
    if (!active_) return;

    // Lazy load shader on first draw
    if (!shader_loaded_) {
        projectile* mutable_this = const_cast<projectile*>(this);
        mutable_this->load_shader("projectile.vs", "projectile.fs");
    }
    if (!shader_loaded_) {
        TraceLog(LOG_FATAL, "projectile: Failed to load shader");
    }

    const int base_alpha = calculate_age_alpha();
    if (base_alpha <= 0) return;

    // Draw trail if enabled
    if (trail_enabled_) {
        draw_trail(cam, window_height);
    }

    // Small calibres (point defence) shrink below one pixel at combat range,
    // so clamp the streak to a minimum on-screen size.
    const float dist = fmaxf(Vector3Distance(cam.position(), position_), 0.001f);
    float min_core = 0.0f;
    if (window_height > 0) {
        const float focal = (0.5f * window_height)
            / tanf(cam.fovy() * DEG2RAD * 0.5f);
        min_core = 1.2f * dist / focal;
    }

    // Additive streak, bright enough to clear the bloom luma threshold
    const float core_radius = fmaxf(fmaxf(radius_ * 0.9f, 0.11f), min_core);
    if (!glow_ready_) {
        return;
    }

    rlDisableDepthMask();
    BeginBlendMode(BLEND_ADDITIVE);

    float color_vec4[4] = {
        color_r_ / 255.0f,
        color_g_ / 255.0f,
        color_b_ / 255.0f,
        base_alpha / 255.0f
    };
    SetShaderValue(shader_, loc_color, color_vec4, SHADER_UNIFORM_VEC4);

    SetShaderValue(shader_, loc_intensity, &intensity_, SHADER_UNIFORM_FLOAT);

    // Stretch the billboard along the travel direction as seen on screen, so a
    // shot crossing the view reads as a tracer and a head-on shot stays a dot.
    const float speed = Vector3Length(velocity_);
    const Vector3 travel = (speed > 1e-4f) ? Vector3Scale(velocity_, 1.0f / speed)
                                           : Vector3 { 0.0f, 0.0f, -1.0f };

    const Vector3 forward = cam.forward();
    const Vector3 right = Vector3Normalize(Vector3CrossProduct(forward, cam.up()));
    const Vector3 up = Vector3CrossProduct(right, forward);

    float along = Vector3DotProduct(travel, right);
    float across = Vector3DotProduct(travel, up);
    const float projected = sqrtf(along * along + across * across);
    if (projected > 1e-4f) {
        along /= projected;
        across /= projected;
    } else {
        along = 1.0f;
        across = 0.0f;
    }

    const Vector3 streak_axis = Vector3Add(
        Vector3Scale(right, along), Vector3Scale(up, across));
    const Vector3 side_axis = Vector3Add(
        Vector3Scale(right, -across), Vector3Scale(up, along));

    const float half_length = core_radius * (1.3f + 2.3f * fminf(projected, 1.0f));
    const float half_width = core_radius * 1.3f;
    const float core_frac = 1.0f / 3.0f;

    float streak_vec3[3] = { streak_axis.x, streak_axis.y, streak_axis.z };
    float side_vec3[3] = { side_axis.x, side_axis.y, side_axis.z };
    SetShaderValue(shader_, loc_streak_axis, streak_vec3, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, loc_side_axis, side_vec3, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, loc_half_length, &half_length, SHADER_UNIFORM_FLOAT);
    SetShaderValue(shader_, loc_half_width, &half_width, SHADER_UNIFORM_FLOAT);
    SetShaderValue(shader_, loc_core_frac, &core_frac, SHADER_UNIFORM_FLOAT);

    float position_vec3[3] = { position_.x, position_.y, position_.z };
    SetShaderValue(shader_, loc_position, position_vec3, SHADER_UNIFORM_VEC3);

    SetShaderValue(shader_, loc_age, &age_, SHADER_UNIFORM_FLOAT);
    SetShaderValue(shader_, loc_lifetime, &lifetime_, SHADER_UNIFORM_FLOAT);

    DrawMesh(glow_mesh_, glow_material_, MatrixIdentity());

    EndBlendMode();
    rlEnableDepthMask();
}

void projectile::draw_trail(const camera_3d& cam, int window_height) const {
    if (age_ < 0.01f) return;

    // Calculate trail length based on velocity and age
    const float trail_speed = Vector3Length(velocity_);
    const float trail_len = fminf(trail_length_, trail_speed * age_);

    if (trail_len < 0.01f) return;

    // Trail direction is opposite to velocity (trail goes backward)
    Vector3 trail_dir = { 0 };
    if (trail_speed > 0.001f) {
        trail_dir = Vector3Scale(velocity_, -1.0f / trail_speed);
    } else {
        trail_dir = { 0.0f, 0.0f, -1.0f };
    }

    // Keep the trail at least ~1.5 px thick so small calibres stay visible.
    const float dist = fmaxf(Vector3Distance(cam.position(), position_), 0.001f);
    float min_radius = 0.0f;
    if (window_height > 0) {
        const float focal = (0.5f * window_height)
            / tanf(cam.fovy() * DEG2RAD * 0.5f);
        min_radius = 0.75f * dist / focal;
    }

    // One camera-facing quad strip replaces the eight trail cylinders.
    const Vector3 view_dir = Vector3Normalize(
        Vector3Subtract(cam.position(), position_));
    Vector3 side = Vector3CrossProduct(trail_dir, view_dir);
    if (Vector3Length(side) < 1e-4f) {
        side = Vector3CrossProduct(trail_dir, cam.up());
    }
    if (Vector3Length(side) < 1e-4f) {
        return;
    }
    side = Vector3Normalize(side);

    const float age_alpha = static_cast<float>(calculate_age_alpha()) / 255.0f;
    const unsigned char red = static_cast<unsigned char>(trail_color_r_);
    const unsigned char green = static_cast<unsigned char>(trail_color_g_);
    const unsigned char blue = static_cast<unsigned char>(trail_color_b_);

    const int segments = 8;
    rlCheckRenderBatchLimit(segments * 6);
    rlBegin(RL_TRIANGLES);
    for (int i = 0; i < segments; i++) {
        const float t0 = static_cast<float>(i) / static_cast<float>(segments);
        const float t1 = static_cast<float>(i + 1) / static_cast<float>(segments);
        const float inv0 = 1.0f - t0;
        const float inv1 = 1.0f - t1;

        const Vector3 p0 = Vector3Add(position_, Vector3Scale(trail_dir, t0 * trail_len));
        const Vector3 p1 = Vector3Add(position_, Vector3Scale(trail_dir, t1 * trail_len));
        const Vector3 s0 = Vector3Scale(
            side, fmaxf(radius_ * 0.4f * sqrtf(inv0), min_radius));
        const Vector3 s1 = Vector3Scale(
            side, fmaxf(radius_ * 0.4f * sqrtf(inv1), min_radius));

        const unsigned char a0 = static_cast<unsigned char>(fminf(
            trail_color_alpha_ * powf(inv0, 1.5f) * age_alpha, 255.0f));
        const unsigned char a1 = static_cast<unsigned char>(fminf(
            trail_color_alpha_ * powf(inv1, 1.5f) * age_alpha, 255.0f));

        rlColor4ub(red, green, blue, a0);
        rlVertex3f(p0.x + s0.x, p0.y + s0.y, p0.z + s0.z);
        rlColor4ub(red, green, blue, a1);
        rlVertex3f(p1.x - s1.x, p1.y - s1.y, p1.z - s1.z);
        rlColor4ub(red, green, blue, a0);
        rlVertex3f(p0.x - s0.x, p0.y - s0.y, p0.z - s0.z);

        rlColor4ub(red, green, blue, a0);
        rlVertex3f(p0.x + s0.x, p0.y + s0.y, p0.z + s0.z);
        rlColor4ub(red, green, blue, a1);
        rlVertex3f(p1.x + s1.x, p1.y + s1.y, p1.z + s1.z);
        rlColor4ub(red, green, blue, a1);
        rlVertex3f(p1.x - s1.x, p1.y - s1.y, p1.z - s1.z);
    }
    rlEnd();
}
