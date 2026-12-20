#include "ship/shield_bubble.hpp"

#include <raymath.h>
#include <rlgl.h>

#include <cmath>

#include "camera.hpp"
#include "utils/shader_manager.hpp"

namespace {

// Same blue as the SHIELD bar in the status panel.
constexpr float kShieldColor[3] = { 88.0f / 255.0f, 180.0f / 255.0f, 1.0f };

// Hits inside this chord distance share one slot, so a multi-barrel volley
// paints one hex lattice instead of several nearly coincident copies. The
// patch radius is 0.42 on the same unit sphere, so this covers hits whose
// patches would overlap.
constexpr float kMergeRadius = 0.34f;
constexpr float kMaxHitStrength = 3.0f;

// Corvette's bubbled half-length and the former fixed hex cell edge: the
// scaling is normalised here so small hulls keep their look, while large hulls
// grow sublinearly (a linear scale makes cells larger than the impact patch on
// thin cross-sections of elongated capital ships).
constexpr float kCorvetteLongestHalfAxis = 11.625f;
constexpr float kBaseCellSize = 0.55f;

} // namespace

shield_bubble::shield_bubble() {
    auto result = shader_manager::instance().load("shield_bubble.vs", "shield_bubble.fs");
    shader_ = result.shader;
    loaded_ = result.success;
    if (!loaded_) {
        return;
    }

    mesh_ = GenMeshSphere(1.0f, 24, 32);

    Image blank = GenImageColor(1, 1, WHITE);
    blank_ = LoadTextureFromImage(blank);
    UnloadImage(blank);

    material_ = {};
    material_.shader = shader_;
    material_.maps = maps_;
    maps_[MATERIAL_MAP_DIFFUSE].texture = blank_;

    loc_hit_dir_ = GetShaderLocation(shader_, "hitDir[0]");
    loc_hit_age_ = GetShaderLocation(shader_, "hitAge[0]");
    loc_hit_strength_ = GetShaderLocation(shader_, "hitStrength[0]");
    loc_hit_count_ = GetShaderLocation(shader_, "hitCount");
    loc_shield_color_ = GetShaderLocation(shader_, "shieldColor");
    loc_shield_radii_ = GetShaderLocation(shader_, "shieldRadii");
    loc_cell_size_ = GetShaderLocation(shader_, "cellSize");
    loc_view_pos_ = GetShaderLocation(shader_, "viewPos");
}

shield_bubble::~shield_bubble() {
    if (!loaded_) {
        return;
    }

    UnloadMesh(mesh_);
    if (blank_.id > 0) {
        UnloadTexture(blank_);
    }
}

void shield_bubble::set_half_extents(const Vector3& half_extents) {
    radii_ = Vector3Scale(half_extents, kRadiusPadding);
    radii_.x = fmaxf(radii_.x, 0.5f);
    radii_.y = fmaxf(radii_.y, 0.5f);
    radii_.z = fmaxf(radii_.z, 0.5f);
    const float longest = fmaxf(radii_.x, fmaxf(radii_.y, radii_.z));
    cell_size_ = kBaseCellSize * sqrtf(longest / kCorvetteLongestHalfAxis);
}

void shield_bubble::hit(const Vector3& world_point, const Vector3& ship_position,
                        float yaw_deg, float strength) {
    Vector3 local = Vector3Subtract(world_point, ship_position);
    local = Vector3RotateByAxisAngle(
        local, Vector3 { 0.0f, 1.0f, 0.0f }, -yaw_deg * DEG2RAD);

    const Vector3 scaled {
        local.x / radii_.x,
        local.y / radii_.y,
        local.z / radii_.z,
    };
    if (Vector3Length(scaled) < 1e-3f) {
        return;
    }

    const Vector3 dir = Vector3Normalize(scaled);
    for (hit_slot& slot : hits_) {
        if (slot.age < 1.0f
            && Vector3Distance(slot.dir, dir) <= kMergeRadius) {
            const float old_strength = slot.strength;
            slot.dir = Vector3Normalize(Vector3Add(
                Vector3Scale(slot.dir, old_strength),
                Vector3Scale(dir, strength)));
            slot.age = 0.0f;
            slot.strength = fminf(old_strength + strength, kMaxHitStrength);
            return;
        }
    }

    hit_slot& slot = hits_[next_slot_];
    next_slot_ = (next_slot_ + 1) % kHitSlots;
    slot.dir = dir;
    slot.age = 0.0f;
    slot.strength = strength;
}

void shield_bubble::update(float dt) {
    const float step = dt / kHitLifetime;
    for (hit_slot& slot : hits_) {
        if (slot.age < 1.0f) {
            slot.age = fminf(slot.age + step, 1.0f);
        }
    }
}

bool shield_bubble::active() const {
    for (const hit_slot& slot : hits_) {
        if (slot.age < 1.0f) {
            return true;
        }
    }
    return false;
}

void shield_bubble::draw(const camera_3d& cam, const Vector3& position,
                         float yaw_deg, float preview_scale) const {
    if (!loaded_ || preview_scale <= 0.001f || !active()) {
        return;
    }

    float dirs[kHitSlots * 3] = {};
    float ages[kHitSlots] = {};
    float strengths[kHitSlots] = {};
    int count = 0;
    for (const hit_slot& slot : hits_) {
        if (slot.age >= 1.0f) {
            continue;
        }
        dirs[count * 3 + 0] = slot.dir.x;
        dirs[count * 3 + 1] = slot.dir.y;
        dirs[count * 3 + 2] = slot.dir.z;
        ages[count] = slot.age;
        strengths[count] = slot.strength;
        count++;
    }
    if (count == 0) {
        return;
    }

    SetShaderValueV(shader_, loc_hit_dir_, dirs, SHADER_UNIFORM_VEC3, count);
    SetShaderValueV(shader_, loc_hit_age_, ages, SHADER_UNIFORM_FLOAT, count);
    SetShaderValueV(shader_, loc_hit_strength_, strengths, SHADER_UNIFORM_FLOAT, count);
    SetShaderValue(shader_, loc_hit_count_, &count, SHADER_UNIFORM_INT);
    SetShaderValue(shader_, loc_shield_color_, kShieldColor, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, loc_shield_radii_, &radii_, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, loc_cell_size_, &cell_size_, SHADER_UNIFORM_FLOAT);

    const Vector3 eye = cam.position();
    const float view_pos[3] = { eye.x, eye.y, eye.z };
    SetShaderValue(shader_, loc_view_pos_, view_pos, SHADER_UNIFORM_VEC3);

    Matrix model = MatrixScale(
        radii_.x * preview_scale, radii_.y * preview_scale, radii_.z * preview_scale);
    model = MatrixMultiply(model, MatrixRotateY(yaw_deg * DEG2RAD));
    model = MatrixMultiply(
        model, MatrixTranslate(position.x, position.y, position.z));

    rlDisableDepthMask();
    BeginBlendMode(BLEND_ALPHA);
    DrawMesh(mesh_, material_, model);
    rlDrawRenderBatchActive();
    EndBlendMode();
    rlEnableDepthMask();
}
