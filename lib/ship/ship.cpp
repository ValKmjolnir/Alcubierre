#include "ship/ship.hpp"

#include <raylib.h>
#include <raymath.h>
#include <rlgl.h>

#include <cmath>

#include "combat/weapon_mount.hpp"
#include "object/model_object.hpp"
#include "object/ship_object.hpp"
#include "rendering/mesh_renderer.hpp"

namespace {

constexpr float kDeathFlashSeconds = 0.12f;
constexpr float kDeathBurstSeconds = 2.60f;
constexpr float kDeathDebrisSeconds = 4.00f;

unsigned int next_debris_seed() {
    static unsigned int seed = 1;
    return seed++;
}

float hash01(unsigned int x) {
    x ^= x >> 16;
    x *= 0x7feb352dU;
    x ^= x >> 15;
    x *= 0x846ca68bU;
    x ^= x >> 16;
    return static_cast<float>(x & 0x00ffffffU) / static_cast<float>(0x00ffffff);
}

} // namespace

ship::ship(mesh_renderer& renderer, const ship_class_def& cls, const Vector3& position,
           float yaw_deg)
    : renderer_(&renderer)
    , class_(&cls)
    , position_(position)
    , yaw_deg_(yaw_deg)
    , health_(cls.durability)
    , capacitor_(cls.capacitor) {
    debris_seed_ = next_debris_seed();
    switch (cls.visual) {
    case hull_visual::procedural_titan:
        hull_ = std::make_unique<ship_object>(
            renderer, hull_class::titan, position, yaw_deg);
        break;
    case hull_visual::glb: {
        auto model = std::make_unique<model_object>(
            renderer, cls.model_path, cls.model_target_length, position, yaw_deg);
        if (!model->loaded()) {
            TraceLog(LOG_WARNING, "ship %s: model %s failed to load", cls.id, cls.model_path);
        }
        hull_ = std::move(model);
        break;
    }
    }

    mounts_.resize(class_->hardpoints.size());

    Vector3 half_extents {};
    if (hull_ && hull_->hull_half_extents(half_extents)) {
        shield_.set_half_extents(half_extents);
    } else {
        shield_.set_half_extents(Vector3 {
            class_->length * 0.30f,
            class_->length * 0.12f,
            class_->length * 0.50f,
        });
    }
}

ship::~ship() = default;

Matrix ship::model_matrix() const {
    return MatrixMultiply(
        MatrixRotateY(yaw_deg_ * DEG2RAD),
        MatrixTranslate(position_.x, position_.y, position_.z));
}

void ship::set_position(const Vector3& position) {
    position_ = position;
    if (hull_) {
        hull_->set_pose(position_, yaw_deg_);
    }
}

void ship::translate(const Vector3& delta) {
    set_position(Vector3Add(position_, delta));
}

void ship::set_yaw_deg(float yaw_deg) {
    while (yaw_deg > 180.0f) {
        yaw_deg -= 360.0f;
    }
    while (yaw_deg <= -180.0f) {
        yaw_deg += 360.0f;
    }

    yaw_deg_ = yaw_deg;
    if (hull_) {
        hull_->set_pose(position_, yaw_deg_);
    }
}

bool ship::align_yaw_to(float target_yaw_deg, float max_turn_deg_per_sec, float dt) {
    float delta = target_yaw_deg - yaw_deg_;
    delta = fmodf(delta + 540.0f, 360.0f) - 180.0f;

    const float step = max_turn_deg_per_sec * dt;
    if (fabsf(delta) <= step) {
        set_yaw_deg(target_yaw_deg);
        return true;
    }

    set_yaw_deg(yaw_deg_ + copysignf(step, delta));
    return false;
}

Vector3 ship::aim_point() const {
    return Vector3Add(position_, Vector3 { 0.0f, class_->length * 0.03f, 0.0f });
}

void ship::update(float dt) {
    if (hull_) {
        hull_->update(dt);
    }

    capacitor_ = fminf(capacitor_ + class_->capacitor_recharge * dt,
                       class_->capacitor);

    if (destroyed()) {
        clear_targets();
        if (!death_.started) {
            death_.started = true;
            death_.time = 0.0f;
            death_.position = position_;
        }
    } else {
        remove_dead_locks();
        if (target_ship_ && target_ship_->destroyed()) {
            clear_aim();
        }
        for (auto& lock : locks_) {
            lock.timer.update(dt);
        }
    }

    if (death_.started) {
        death_.time += dt;
    }

    const Matrix model = model_matrix();
    for (auto& mount : mounts_) {
        if (mount) {
            mount->update(dt, model);
        }
    }

    shield_.update(dt);
}

void ship::set_preview_scale(float scale) {
    preview_scale_ = Clamp(scale, 0.0f, 1.0f);
    if (hull_) {
        hull_->set_preview_scale(preview_scale_);
    }
    for (const auto& mount : mounts_) {
        if (mount) {
            mount->set_preview_scale(preview_scale_, position_);
        }
    }
}

void ship::draw(const camera_3d& cam, int window_height) const {
    if (preview_scale_ <= 0.001f) {
        return;
    }

    if (death_.started) {
        draw_death(cam, window_height);
        return;
    }

    draw_hull(cam, window_height);
    shield_.draw(cam, position_, yaw_deg_, preview_scale_);
}

void ship::draw_hull(const camera_3d& cam, int window_height) const {
    if (hull_) {
        hull_->draw(cam, window_height);
    }

    for (const auto& mount : mounts_) {
        if (mount) {
            mount->draw(*renderer_, cam, window_height);
        }
    }
}

void ship::draw_death(const camera_3d& cam, int window_height) const {
    const float t = death_.time;
    const float length = class_->length;
    const Vector3 center = death_.position;

    if (t < kDeathFlashSeconds) {
        draw_hull(cam, window_height);

        const float fade = 1.0f - t / kDeathFlashSeconds;
        const Color tint {
            255, 190, 120,
            static_cast<unsigned char>(215.0f * fade)
        };
        rlDisableDepthMask();
        BeginBlendMode(BLEND_ALPHA);
        DrawSphereEx(center, length * 0.42f, 8, 12, tint);
        EndBlendMode();
        rlEnableDepthMask();
    }

    if (t < kDeathBurstSeconds) {
        const float progress = t / kDeathBurstSeconds;
        burst_.draw(cam, center, length * 2.40f, progress, debris_seed_);
    }

    if (t > 0.08f && t < kDeathDebrisSeconds) {
        const int count = (length >= 100.0f) ? 16 : 8;
        const float fade = 1.0f - Clamp((t - 2.0f) / 2.0f, 0.0f, 1.0f);
        const float heat = Clamp(1.0f - t / 0.5f, 0.0f, 1.0f);

        const Vector3 forward = cam.forward();
        const Vector3 right = Vector3Normalize(Vector3CrossProduct(forward, cam.up()));
        const Vector3 up = Vector3CrossProduct(right, forward);

        BeginBlendMode(BLEND_ALPHA);
        rlCheckRenderBatchLimit(count * 12);
        rlBegin(RL_TRIANGLES);
        for (int i = 0; i < count; i++) {
            const unsigned int base = debris_seed_ + static_cast<unsigned int>(i) * 3u;
            const float angle = hash01(base) * 2.0f * PI;
            const float z = hash01(base + 1u) * 2.0f - 1.0f;
            const float radial = sqrtf(fmaxf(1.0f - z * z, 0.0f));
            const Vector3 dir { radial * cosf(angle), z, radial * sinf(angle) };
            const float speed = length * 0.15f * (0.55f + 0.9f * hash01(base + 2u));
            const float size = length * (0.020f + 0.045f * hash01(base + 100u));
            const float spin = (hash01(base + 200u) - 0.5f) * 10.0f;

            const Vector3 p = Vector3Add(center, Vector3Scale(dir, speed * t));
            const float turn = spin * t;
            const Vector3 ex = Vector3Add(
                Vector3Scale(right, cosf(turn)), Vector3Scale(up, sinf(turn)));
            const Vector3 ey = Vector3Add(
                Vector3Scale(right, -sinf(turn)), Vector3Scale(up, cosf(turn)));

            const Vector3 e0 = Vector3Add(
                Vector3Scale(ex, -size), Vector3Scale(ey, -size * 0.6f));
            const Vector3 e1 = Vector3Add(
                Vector3Scale(ex, size), Vector3Scale(ey, -size * 0.6f));
            const Vector3 e2 = Vector3Add(
                Vector3Scale(ex, size), Vector3Scale(ey, size * 0.6f));
            const Vector3 e3 = Vector3Add(
                Vector3Scale(ex, -size), Vector3Scale(ey, size * 0.6f));

            const Color color {
                static_cast<unsigned char>(90.0f + 160.0f * heat),
                static_cast<unsigned char>(88.0f + 70.0f * heat),
                static_cast<unsigned char>(96.0f + 10.0f * heat),
                static_cast<unsigned char>(235.0f * fade)
            };

            const Vector3 q0 = Vector3Add(p, e0);
            const Vector3 q1 = Vector3Add(p, e1);
            const Vector3 q2 = Vector3Add(p, e2);
            const Vector3 q3 = Vector3Add(p, e3);

            rlColor4ub(color.r, color.g, color.b, color.a);
            rlVertex3f(q0.x, q0.y, q0.z);
            rlVertex3f(q1.x, q1.y, q1.z);
            rlVertex3f(q2.x, q2.y, q2.z);
            rlVertex3f(q0.x, q0.y, q0.z);
            rlVertex3f(q2.x, q2.y, q2.z);
            rlVertex3f(q3.x, q3.y, q3.z);
        }
        rlEnd();
        EndBlendMode();
    }
}

bool ship::blocks_line(const Vector3& from, const Vector3& to) const {
    if (destroyed()) {
        return false;
    }
    return hull_ ? hull_->blocks_line(from, to) : false;
}

int ship::lock_index(const ship* target) const {
    if (target == nullptr) {
        return -1;
    }
    for (int i = 0; i < static_cast<int>(locks_.size()); i++) {
        if (locks_[i].target == target) {
            return i;
        }
    }
    return -1;
}

const ship* ship::lock_target(int index) const {
    if (index < 0 || index >= static_cast<int>(locks_.size())) {
        return nullptr;
    }
    return locks_[index].target;
}

float ship::lock_progress(int index) const {
    if (index < 0 || index >= static_cast<int>(locks_.size())) {
        return 0.0f;
    }
    return locks_[index].timer.progress();
}

bool ship::lock_complete(int index) const {
    if (index < 0 || index >= static_cast<int>(locks_.size())) {
        return false;
    }
    return locks_[index].timer.locked();
}

bool ship::is_locking(const ship* target) const {
    const int index = lock_index(target);
    return index >= 0 && !locks_[index].timer.locked();
}

bool ship::is_locked(const ship* target) const {
    const int index = lock_index(target);
    return index >= 0 && locks_[index].timer.locked();
}

float ship::lock_progress(const ship* target) const {
    const int index = lock_index(target);
    return index >= 0 ? locks_[index].timer.progress() : 0.0f;
}

void ship::remove_dead_locks() {
    for (auto it = locks_.begin(); it != locks_.end();) {
        if (it->target == nullptr || it->target->destroyed()) {
            if (it->target == target_ship_) {
                clear_aim();
            }
            it = locks_.erase(it);
        } else {
            ++it;
        }
    }
}

void ship::aim_at(const Vector3& world_point) {
    target_ = world_point;
    target_ship_ = nullptr;
    has_target_ = true;

    for (auto& mount : mounts_) {
        if (mount) {
            mount->set_target(world_point);
        }
    }
}

void ship::aim_at(ship& target) {
    if (lock_index(&target) < 0) {
        locks_.push_back(outgoing_lock { &target, target_lock {} });
    }

    target_ = target.aim_point();
    target_ship_ = &target;
    has_target_ = true;

    for (auto& mount : mounts_) {
        if (mount) {
            mount->set_target(target);
        }
    }
}

void ship::clear_aim() {
    has_target_ = false;
    target_ship_ = nullptr;

    for (auto& mount : mounts_) {
        if (mount) {
            mount->clear_target();
        }
    }
}

void ship::clear_targets() {
    clear_aim();
    locks_.clear();
}

bool ship::install_weapon(int slot_index, const weapon_def& def) {
    if (slot_index < 0 || slot_index >= static_cast<int>(mounts_.size())) {
        return false;
    }

    const hardpoint_def& slot = class_->hardpoints[slot_index];
    if (!weapon_fits(slot.size, def.size)) {
        TraceLog(LOG_WARNING, "ship %s: %s does not fit hardpoint %d",
                 class_->id, def.id, slot_index);
        return false;
    }

    mounts_[slot_index] = std::make_unique<weapon_mount>(def, slot);
    mounts_[slot_index]->set_owner(*this);
    if (target_ship_) {
        mounts_[slot_index]->set_target(*target_ship_);
    } else if (has_target_) {
        mounts_[slot_index]->set_target(target_);
    }
    return true;
}

void ship::remove_weapon(int slot_index) {
    if (slot_index >= 0 && slot_index < static_cast<int>(mounts_.size())) {
        mounts_[slot_index].reset();
    }
}

weapon_mount* ship::mount_at(int slot_index) {
    if (slot_index < 0 || slot_index >= static_cast<int>(mounts_.size())) {
        return nullptr;
    }
    return mounts_[slot_index].get();
}

const weapon_mount* ship::mount_at(int slot_index) const {
    if (slot_index < 0 || slot_index >= static_cast<int>(mounts_.size())) {
        return nullptr;
    }
    return mounts_[slot_index].get();
}

void ship::take_damage(float amount) {
    float remaining = fmaxf(amount, 0.0f);

    const float shield_absorbed = fminf(health_.shield, remaining);
    health_.shield -= shield_absorbed;
    remaining -= shield_absorbed;

    const float armor_absorbed = fminf(health_.armor, remaining);
    health_.armor -= armor_absorbed;
    remaining -= armor_absorbed;

    const float structure_absorbed = fminf(health_.structure, remaining);
    health_.structure -= structure_absorbed;
}

bool ship::shield_impact(const Vector3& from, const Vector3& to, Vector3& out) const {
    if (health_.shield <= 0.0f) {
        return false;
    }

    const Vector3 radii = shield_.radii();
    const float yaw = yaw_deg_ * DEG2RAD;
    const Vector3 local_from = Vector3Transform(
        Vector3Subtract(from, position_), MatrixRotateY(-yaw));
    const Vector3 local_to = Vector3Transform(
        Vector3Subtract(to, position_), MatrixRotateY(-yaw));

    // Normalising by the half axes turns the ellipsoid into a unit sphere, so
    // the impact is a plain ray-sphere intersection.
    const Vector3 origin {
        local_from.x / radii.x,
        local_from.y / radii.y,
        local_from.z / radii.z,
    };
    const Vector3 delta {
        (local_to.x - local_from.x) / radii.x,
        (local_to.y - local_from.y) / radii.y,
        (local_to.z - local_from.z) / radii.z,
    };

    const float a = Vector3DotProduct(delta, delta);
    if (a < 1e-8f) {
        return false;
    }

    const float b = 2.0f * Vector3DotProduct(origin, delta);
    const float c = Vector3DotProduct(origin, origin) - 1.0f;
    const float discriminant = b * b - 4.0f * a * c;
    if (discriminant < 0.0f) {
        return false;
    }

    const float t = (-b - sqrtf(discriminant)) / (2.0f * a);
    if (t < 0.0f || t > 1.0f) {
        return false;
    }

    const Vector3 unit = Vector3Add(origin, Vector3Scale(delta, t));
    const Vector3 local_hit {
        unit.x * radii.x,
        unit.y * radii.y,
        unit.z * radii.z,
    };
    out = Vector3Add(position_, Vector3Transform(local_hit, MatrixRotateY(yaw)));
    return true;
}

void ship::take_damage(float amount, const Vector3& impact_world) {
    const bool hit_shield = amount > 0.0f && health_.shield > 0.0f;
    take_damage(amount);

    if (hit_shield) {
        shield_.hit(impact_world, position_, yaw_deg_, 1.0f);
    }
}

void ship::repair_shield(float amount) {
    health_.shield = fminf(health_.shield + fmaxf(amount, 0.0f),
                           class_->durability.shield);
}

void ship::repair_armor(float amount) {
    health_.armor = fminf(health_.armor + fmaxf(amount, 0.0f),
                          class_->durability.armor);
}

bool ship::consume_capacitor(float amount) {
    if (amount <= 0.0f) {
        return true;
    }
    if (capacitor_ + 1e-4f < amount) {
        return false;
    }
    capacitor_ -= amount;
    return true;
}
