#include "combat/weapon_mount.hpp"

#include <raylib.h>
#include <raymath.h>
#include <rlgl.h>

#include <cmath>

#include "object/asteroid_field.hpp"
#include "object/drone.hpp"
#include "object/laser_beam.hpp"
#include "object/projectile.hpp"
#include "ship/ore_def.hpp"
#include "ship/ship.hpp"
#include "rendering/mesh_renderer.hpp"

namespace {

constexpr float kBarrelSpacing = 0.34f;
constexpr float kBarrelAxisY = 0.30f;
constexpr float kBarrelStartZ = 0.35f;
constexpr float kImpactDuration = 0.16f;

constexpr float kHeatPerCycle = 0.02f;
constexpr float kHeatDownPerSecond = 0.08f;
constexpr float kOverloadDamageScale = 1.15f;
constexpr float kOverloadCooldownScale = 0.85f;
constexpr float kBurnoutIntegrityLoss = 0.25f;
constexpr float kRestartHeatThreshold = 0.40f;

float clampf(float value, float lo, float hi) {
    return fminf(fmaxf(value, lo), hi);
}

Vector3 dir_transform(const Vector3& d, const Matrix& m) {
    return Vector3 {
        d.x * m.m0 + d.y * m.m4 + d.z * m.m8,
        d.x * m.m1 + d.y * m.m5 + d.z * m.m9,
        d.x * m.m2 + d.y * m.m6 + d.z * m.m10,
    };
}

Vector3 dir_transform_inverse(const Vector3& d, const Matrix& m) {
    return Vector3 {
        d.x * m.m0 + d.y * m.m1 + d.z * m.m2,
        d.x * m.m4 + d.y * m.m5 + d.z * m.m6,
        d.x * m.m8 + d.y * m.m9 + d.z * m.m10,
    };
}

Vector3 any_perpendicular(const Vector3& v) {
    const Vector3 helper = (fabsf(v.y) > 0.9f) ? Vector3 { 1.0f, 0.0f, 0.0f }
                                               : Vector3 { 0.0f, 1.0f, 0.0f };
    Vector3 p = Vector3CrossProduct(helper, v);
    if (Vector3Length(p) < 1e-4f) {
        p = Vector3 { 1.0f, 0.0f, 0.0f };
    }
    return Vector3Normalize(p);
}

Matrix basis(const Vector3& x, const Vector3& y, const Vector3& z) {
    Matrix m = { 0 };
    m.m0 = x.x;
    m.m1 = x.y;
    m.m2 = x.z;
    m.m4 = y.x;
    m.m5 = y.y;
    m.m6 = y.z;
    m.m8 = z.x;
    m.m9 = z.y;
    m.m10 = z.z;
    m.m15 = 1.0f;
    return m;
}

Vector3 target_entity_velocity(const targetable* entity) {
    if (!entity) {
        return {};
    }
    if (entity->kind() == target_kind::ship) {
        return static_cast<const ship*>(entity)->velocity();
    }
    if (entity->kind() == target_kind::drone) {
        return static_cast<const drone*>(entity)->velocity();
    }
    return {};
}

// Solves |target + velocity * t - origin| = projectile_speed * t for the
// earliest positive intercept time and returns the target point at that time.
Vector3 lead_target_point(const Vector3& origin, const Vector3& target_point,
                          const Vector3& target_velocity, float speed,
                          float* time_out = nullptr) {
    if (time_out) {
        *time_out = 0.0f;
    }
    if (speed <= 1e-4f) {
        return target_point;
    }
    const Vector3 rel = Vector3Subtract(target_point, origin);
    const float a = Vector3DotProduct(target_velocity, target_velocity)
        - speed * speed;
    const float b = 2.0f * Vector3DotProduct(rel, target_velocity);
    const float c = Vector3DotProduct(rel, rel);
    float best = -1.0f;
    if (fabsf(a) < 1e-5f) {
        if (fabsf(b) > 1e-5f) {
            const float t = -c / b;
            if (t > 1e-4f) {
                best = t;
            }
        }
    } else {
        const float discriminant = b * b - 4.0f * a * c;
        if (discriminant >= 0.0f) {
            const float root = sqrtf(discriminant);
            const float t1 = (-b - root) / (2.0f * a);
            const float t2 = (-b + root) / (2.0f * a);
            if (t1 > 1e-4f) {
                best = t1;
            }
            if (t2 > 1e-4f && (best < 0.0f || t2 < best)) {
                best = t2;
            }
        }
    }
    if (best <= 0.0f) {
        return target_point;
    }
    if (time_out) {
        *time_out = best;
    }
    return Vector3Add(target_point,
                      Vector3Scale(target_velocity, best));
}

} // namespace

weapon_mount::weapon_mount(const weapon_def& def, const hardpoint_def& slot)
    : def_(&def)
    , slot_(&slot) {
    base_mesh_ = GenMeshCylinder(1.0f, 0.18f, 16);
    housing_mesh_ = GenMeshCylinder(0.78f, 0.55f, 12);
    meshes_ready_ = true;

    for (int i = 0; i < def_->barrel_count; i++) {
        const float x = (static_cast<float>(i) - (def_->barrel_count - 1) * 0.5f) * kBarrelSpacing;
        const Vector3 offset {
            x, kBarrelAxisY, -(kBarrelStartZ + def_->barrel_length * 0.5f) };
        barrel_offsets_.push_back(offset);

        Matrix local = MatrixTranslate(0.0f, -def_->barrel_length * 0.5f, 0.0f);
        local = MatrixMultiply(local, MatrixRotateX(-90.0f * DEG2RAD));
        local = MatrixMultiply(local, MatrixTranslate(offset.x, offset.y, offset.z));
        barrel_locals_.push_back(local);
    }

    if (def_->barrel_count > 0) {
        barrel_mesh_ = GenMeshCylinder(def_->barrel_radius, def_->barrel_length, 8);
    }

    if (def_->delivery == weapon_delivery::beam) {
        for (int i = 0; i < def_->barrel_count; i++) {
            auto beam = std::make_unique<laser_beam>();
            beam->set_color(def_->color.r, def_->color.g, def_->color.b, 255);
            beam->set_width(def_->beam_width);
            beam->set_pulse_enabled(def_->pulse_speed > 0.0f);
            beam->set_pulse_speed(def_->pulse_speed);
            beam->set_firing(false);
            beams_.push_back(std::move(beam));
        }
    } else if (def_->delivery == weapon_delivery::projectile) {
        for (int i = 0; i < def_->barrel_count; i++) {
            auto shot = std::make_unique<projectile>();
            shot->set_color(def_->color.r, def_->color.g, def_->color.b, 255);
            shot->set_radius(def_->projectile_radius);
            shot->set_lifetime(def_->projectile_lifetime);
            shot->set_trail_enabled(true);
            shot->set_trail_length(fmaxf(1.0f, def_->projectile_speed * 0.02f));
            shot->set_trail_color(def_->color.r, def_->color.g, def_->color.b, 180);
            shot->set_active(false);
            shot_entry entry;
            entry.shot = std::move(shot);
            shots_.push_back(std::move(entry));
        }
    }
}

weapon_mount::~weapon_mount() {
    if (!meshes_ready_) {
        return;
    }
    UnloadMesh(base_mesh_);
    UnloadMesh(housing_mesh_);
    if (barrel_mesh_.vertexCount > 0) {
        UnloadMesh(barrel_mesh_);
    }
}

void weapon_mount::set_target(const Vector3& world_point) {
    target_ = world_point;
    target_entity_ = nullptr;
    has_target_ = true;
}

void weapon_mount::set_target(targetable& target) {
    target_ = target.aim_point();
    target_entity_ = &target;
    has_target_ = true;
}

void weapon_mount::clear_target() {
    has_target_ = false;
    target_entity_ = nullptr;
}

ship* weapon_mount::target_ship() const {
    if (!target_entity_ || target_entity_->kind() != target_kind::ship) {
        return nullptr;
    }
    return static_cast<ship*>(target_entity_);
}

asteroid_rock* weapon_mount::target_asteroid() const {
    if (!target_entity_ || target_entity_->kind() != target_kind::asteroid) {
        return nullptr;
    }
    return static_cast<asteroid_rock*>(target_entity_);
}

drone* weapon_mount::target_drone() const {
    if (!target_entity_ || target_entity_->kind() != target_kind::drone) {
        return nullptr;
    }
    return static_cast<drone*>(target_entity_);
}

void weapon_mount::toggle_online() {
    if (burned_out()) {
        return;
    }
    if (online_) {
        online_ = false;
        overloaded_ = false;
        return;
    }
    if (heat_ > kRestartHeatThreshold) {
        return;
    }
    online_ = true;
}

void weapon_mount::toggle_overload() {
    if (!online_ || burned_out()) {
        return;
    }
    overloaded_ = !overloaded_;
}

float weapon_mount::effective_damage() const {
    const float skill_mult =
        owner_ ? owner_->weapon_damage_multiplier() : 1.0f;
    return def_->damage * (overloaded_ ? kOverloadDamageScale : 1.0f)
        * skill_mult;
}

float weapon_mount::effective_cooldown() const {
    return def_->cooldown * (overloaded_ ? kOverloadCooldownScale : 1.0f);
}

float weapon_mount::effective_repair() const {
    const float skill_mult = owner_ ? owner_->repair_multiplier() : 1.0f;
    return def_->repair_amount * (overloaded_ ? kOverloadDamageScale : 1.0f)
        * skill_mult;
}

void weapon_mount::report_hit(const combat_damage_roll& roll,
                              targetable* target) const {
    ship* hit_ship = nullptr;
    drone* hit_drone = nullptr;
    if (target && target->kind() == target_kind::ship) {
        hit_ship = static_cast<ship*>(target);
    } else if (target && target->kind() == target_kind::drone) {
        hit_drone = static_cast<drone*>(target);
    }
    if (!owner_ || (!hit_ship && !hit_drone)) {
        return;
    }
    if (hit_ship) {
        hit_ship->record_attacker(owner_);
    }
    combat_feed& feed = combat_feed::singleton();
    combat_hit hit;
    hit.attacker = owner_;
    hit.victim = hit_ship;
    hit.weapon = def_;
    hit.damage = roll.damage;
    hit.quality = roll.quality;
    if (hit_drone) {
        hit.victim_entity = hit_drone;
        hit.victim_label = hit_drone->def().name;
        hit.victim_player_owned = feed.player() == hit_drone->owner();
    }
    feed.report(hit);
}

Vector3 weapon_mount::muzzle_position(int barrel) const {
    const Vector3 center = barrel_offsets_[barrel];
    const Vector3 local = Vector3Add(center, Vector3 { 0.0f, 0.0f, -def_->barrel_length * 0.5f });
    return Vector3Transform(local, gun_transform_);
}

Vector3 weapon_mount::fire_direction() const {
    return Vector3Normalize(dir_transform(Vector3 { 0.0f, 0.0f, -1.0f }, gun_transform_));
}

void weapon_mount::update_transforms(const Matrix& ship_model, bool& in_arc) {
    const float scale = def_->turret_scale;

    const Vector3 rest = Vector3Normalize(slot_->forward);
    const Vector3 mount_up = Vector3Normalize(slot_->up);

    Vector3 up_ortho = Vector3Subtract(
        mount_up, Vector3Scale(rest, Vector3DotProduct(mount_up, rest)));
    if (Vector3Length(up_ortho) < 1e-4f) {
        up_ortho = Vector3 { 0.0f, 1.0f, 0.0f };
    }
    up_ortho = Vector3Normalize(up_ortho);
    const Vector3 rest_right = Vector3Normalize(Vector3CrossProduct(rest, up_ortho));

    in_arc = true;
    Vector3 local_aim = rest;
    if (target_entity_) {
        target_ = target_entity_->aim_point();
    }
    if (has_target_) {
        const Vector3 mount_world = Vector3Transform(slot_->position, ship_model);
        Vector3 aim_target = target_;
        if (def_->delivery == weapon_delivery::projectile) {
            aim_target = lead_target_point(
                mount_world, target_,
                target_entity_velocity(target_entity_),
                def_->projectile_speed);
        }
        const Vector3 world_dir = Vector3Normalize(
            Vector3Subtract(aim_target, mount_world));
        const Vector3 local_dir = Vector3Normalize(dir_transform_inverse(world_dir, ship_model));

        const float yaw_raw = atan2f(Vector3DotProduct(local_dir, rest_right),
                                     Vector3DotProduct(local_dir, rest));
        const float pitch_raw = asinf(
            clampf(Vector3DotProduct(local_dir, up_ortho), -1.0f, 1.0f));
        const float yaw_limit = slot_->yaw_arc_deg * DEG2RAD;
        const float pitch_min = slot_->pitch_min_deg * DEG2RAD;
        const float pitch_max = slot_->pitch_max_deg * DEG2RAD;

        in_arc = fabsf(yaw_raw) <= yaw_limit
              && pitch_raw >= pitch_min && pitch_raw <= pitch_max;

        const float yaw = clampf(yaw_raw, -yaw_limit, yaw_limit);
        const float pitch = clampf(pitch_raw, pitch_min, pitch_max);

        local_aim = Vector3Add(
            Vector3Add(Vector3Scale(rest, cosf(pitch) * cosf(yaw)),
                       Vector3Scale(rest_right, cosf(pitch) * sinf(yaw))),
            Vector3Scale(up_ortho, sinf(pitch)));
        local_aim = Vector3Normalize(local_aim);
    }

    Vector3 gun_up = Vector3Subtract(
        up_ortho, Vector3Scale(local_aim, Vector3DotProduct(up_ortho, local_aim)));
    if (Vector3Length(gun_up) < 1e-4f) {
        gun_up = any_perpendicular(local_aim);
    }
    gun_up = Vector3Normalize(gun_up);
    const Vector3 gun_right = Vector3Normalize(Vector3CrossProduct(local_aim, gun_up));

    const Vector3 slot_pos = slot_->position;
    const Matrix to_ship = MatrixTranslate(slot_pos.x, slot_pos.y, slot_pos.z);

    const Vector3 base_x = any_perpendicular(mount_up);
    const Vector3 base_z = Vector3CrossProduct(base_x, mount_up);
    base_transform_ = MatrixScale(scale, scale, scale);
    base_transform_ = MatrixMultiply(
        base_transform_, MatrixTranslate(0.0f, -0.09f * scale, 0.0f));
    base_transform_ = MatrixMultiply(base_transform_, basis(base_x, mount_up, base_z));
    base_transform_ = MatrixMultiply(base_transform_, to_ship);
    base_transform_ = MatrixMultiply(base_transform_, ship_model);

    gun_transform_ = MatrixScale(scale, scale, scale);
    gun_transform_ = MatrixMultiply(
        gun_transform_, MatrixTranslate(0.0f, 0.10f * scale, 0.0f));
    gun_transform_ = MatrixMultiply(
        gun_transform_, basis(gun_right, gun_up, Vector3Scale(local_aim, -1.0f)));
    gun_transform_ = MatrixMultiply(gun_transform_, to_ship);
    gun_transform_ = MatrixMultiply(gun_transform_, ship_model);
}

weapon_runtime_state weapon_mount::runtime_state() const {
    weapon_runtime_state state;
    state.cooldown = cooldown_;
    state.beam_damage_timer = beam_damage_timer_;
    state.cycle_progress = cycle_progress_;
    state.heat = heat_;
    state.integrity = integrity_;
    state.online = online_;
    state.overloaded = overloaded_;
    state.cycling = cycling_;
    return state;
}

void weapon_mount::restore_runtime_state(const weapon_runtime_state& state) {
    cooldown_ = fmaxf(state.cooldown, 0.0f);
    beam_damage_timer_ = fmaxf(state.beam_damage_timer, 0.0f);
    cycle_progress_ = clampf(state.cycle_progress, 0.0f, 1.0f);
    heat_ = clampf(state.heat, 0.0f, 1.0f);
    integrity_ = clampf(state.integrity, 0.0f, 1.0f);
    online_ = state.online;
    overloaded_ = state.overloaded;
    cycling_ = state.cycling;
}

void weapon_mount::sync_pose(const Matrix& ship_model) {
    bool in_arc = true;
    update_transforms(ship_model, in_arc);
}

void weapon_mount::update(float dt, const Matrix& ship_model) {
    bool in_arc = true;
    update_transforms(ship_model, in_arc);

    const Vector3 fire_dir = fire_direction();

    impact_time_ += dt;

    const bool can_fire = online_ && !burned_out();
    const Vector3 mount_world = Vector3Transform(slot_->position, ship_model);
    const bool mining = def_->category == weapon_category::mining;
    ship* target_ship_ptr = target_ship();
    asteroid_rock* target_asteroid_ptr = target_asteroid();
    drone* target_drone_ptr = target_drone();
    const bool target_is_asteroid = target_asteroid_ptr != nullptr;
    const bool target_allowed = mining ? target_is_asteroid : !target_is_asteroid;
    const bool lock_ready = target_entity_ == nullptr
        || (owner_ != nullptr && owner_->is_locked(target_entity_));
    const bool engaged = has_target_ && in_arc && lock_ready && target_allowed
        && Vector3Distance(mount_world, target_) <= def_->range;

    const float cap_cost = def_->capacitor_cost;
    const bool powered = cap_cost <= 0.0f
        || (owner_ != nullptr && owner_->capacitor() + 1e-4f >= cap_cost);
    bool active = false;
    bool cycling = false;
    bool cycled = false;

    if (def_->delivery == weapon_delivery::beam) {
        const bool engaged_conditions = can_fire && engaged;
        const bool target_in_range = engaged_conditions && powered;
        active = target_in_range;
        cycling = engaged_conditions;

        for (size_t i = 0; i < beams_.size(); i++) {
            auto& beam = *beams_[i];
            beam.update(dt);

            if (!target_in_range) {
                beam.set_firing(false);
                continue;
            }

            const Vector3 start = muzzle_position(static_cast<int>(i));
            if (Vector3Distance(start, target_) > def_->range) {
                beam.set_firing(false);
                continue;
            }

            const float reach = fmaxf(
                Vector3DotProduct(Vector3Subtract(target_, start), fire_dir), 0.0f);
            Vector3 end = Vector3Add(start, Vector3Scale(fire_dir, reach));
            Vector3 shield_point;
            if (target_ship_ptr
                && target_ship_ptr->shield_impact(start, target_, shield_point)) {
                end = shield_point;
            }
            beam.set_positions(start, end);
            beam.set_firing(true);
        }

        beam_damage_timer_ = fmaxf(beam_damage_timer_ - dt, 0.0f);
        if (engaged_conditions && beam_damage_timer_ <= 0.0f) {
            if (target_in_range
                && (owner_ == nullptr || owner_->consume_capacitor(cap_cost))) {
                for (auto& beam : beams_) {
                    beam->trigger_flash();
                }
                if (mining && target_asteroid_ptr && owner_) {
                    int yield_amount = int(float(def_->mining_yield)
                        * owner_->mining_yield_multiplier() + 0.5f);
                    if (def_->mining_yield > 0 && yield_amount < 1) {
                        yield_amount = 1;
                    }
                    const int extracted =
                        target_asteroid_ptr->extract_ore(yield_amount);
                    if (extracted > 0) {
                        owner_->deliver_ore(
                            ore_for(target_asteroid_ptr->ore)->id, extracted);
                    }
                    beam_damage_timer_ = effective_cooldown();
                    cycled = true;
                } else if (target_ship_ptr) {
                    Vector3 shield_point;
                    const bool has_muzzle = !barrel_offsets_.empty();
                    const combat_damage_roll roll =
                        roll_combat_damage(effective_damage());
                    if (has_muzzle
                        && target_ship_ptr->shield_impact(
                            muzzle_position(0), target_, shield_point)) {
                        target_ship_ptr->take_damage(roll.damage, shield_point);
                    } else {
                        target_ship_ptr->take_damage(roll.damage);
                    }
                    report_hit(roll, target_entity_);
                    beam_damage_timer_ = effective_cooldown();
                    cycled = true;
                } else if (target_drone_ptr) {
                    const combat_damage_roll roll =
                        roll_combat_damage(effective_damage());
                    target_drone_ptr->take_damage(roll.damage);
                    report_hit(roll, target_entity_);
                    beam_damage_timer_ = effective_cooldown();
                    cycled = true;
                }
            }
        }
    } else if (def_->delivery == weapon_delivery::projectile) {
        active = can_fire && engaged;
        cycling = active;
        cooldown_ -= dt;
        for (shot_entry& entry : shots_) {
            projectile& shot = *entry.shot;
            const Vector3 previous = shot.position();
            shot.update(dt);

            if (!shot.is_active()) {
                entry.target = nullptr;
                continue;
            }
            targetable* shot_target = entry.target;
            if (!shot_target) {
                continue;
            }
            ship* shot_ship = shot_target->kind() == target_kind::ship
                ? static_cast<ship*>(shot_target) : nullptr;
            drone* shot_drone = shot_target->kind() == target_kind::drone
                ? static_cast<drone*>(shot_target) : nullptr;
            if ((!shot_ship && !shot_drone) || shot_target->destroyed()
                || (shot_ship && shot_ship->warping())) {
                shot.set_active(false);
                entry.target = nullptr;
                continue;
            }

            if (shot_ship) {
                Vector3 shield_point;
                if (shot_ship->shield_impact(previous, shot.position(), shield_point)) {
                    const combat_damage_roll roll = roll_combat_damage(effective_damage());
                    shot_ship->take_damage(roll.damage, shield_point);
                    report_hit(roll, shot_target);
                    shot.set_active(false);
                    entry.target = nullptr;
                    impact_point_ = shield_point;
                    impact_time_ = 0.0f;
                    continue;
                }

                if (shot_ship->blocks_line(previous, shot.position())) {
                    const combat_damage_roll roll = roll_combat_damage(effective_damage());
                    shot_ship->take_damage(roll.damage, previous);
                    report_hit(roll, shot_target);
                    shot.set_active(false);
                    entry.target = nullptr;
                    impact_point_ = previous;
                    impact_time_ = 0.0f;
                }
            } else if (shot_drone) {
                const Vector3 current = shot.position();
                const Vector3 segment = Vector3Subtract(current, previous);
                const float length2 = Vector3DotProduct(segment, segment);
                float t = 0.0f;
                if (length2 > 1e-8f) {
                    t = clampf(
                        Vector3DotProduct(
                            Vector3Subtract(shot_drone->aim_point(),
                                            previous),
                            segment) / length2,
                        0.0f, 1.0f);
                }
                const Vector3 closest =
                    Vector3Add(previous, Vector3Scale(segment, t));
                const float radius =
                    fmaxf(shot_drone->marker_length() * 0.5f, 1.5f);
                if (Vector3Distance(closest, shot_drone->aim_point())
                    <= radius) {
                    const combat_damage_roll roll =
                        roll_combat_damage(effective_damage());
                    shot_drone->take_damage(roll.damage);
                    report_hit(roll, shot_target);
                    shot.set_active(false);
                    entry.target = nullptr;
                    impact_point_ = closest;
                    impact_time_ = 0.0f;
                }
            }
        }

        if (can_fire && engaged && cooldown_ <= 0.0f) {
            const Vector3 target_velocity =
                target_entity_velocity(target_entity_);
            for (size_t i = 0; i < shots_.size(); i++) {
                shot_entry& entry = shots_[i];
                projectile& shot = *entry.shot;
                if (shot.is_active()) {
                    continue;
                }
                const Vector3 origin =
                    muzzle_position(static_cast<int>(i));
                Vector3 aim = target_;
                float lead_time = 0.0f;
                if (target_entity_
                    && (target_ship_ptr || target_drone_ptr)) {
                    aim = lead_target_point(
                        origin, target_entity_->aim_point(),
                        target_velocity, def_->projectile_speed,
                        &lead_time);
                }
                Vector3 direction = Vector3Subtract(aim, origin);
                const float length = Vector3Length(direction);
                direction = (length > 1e-5f)
                    ? Vector3Scale(direction, 1.0f / length)
                    : fire_dir;
                shot.set_position(origin);
                shot.set_velocity(
                    Vector3Scale(direction, def_->projectile_speed));
                shot.set_age(0.0f);
                shot.set_lifetime(fmaxf(
                    def_->projectile_lifetime, lead_time + 0.15f));
                shot.set_active(true);
                entry.target = target_entity_;
            }
            cooldown_ = effective_cooldown();
            cycled = true;
        }
    } else if (def_->delivery == weapon_delivery::utility && owner_) {
        const ship_durability& current = owner_->health();
        const ship_durability& maximum = owner_->max_health();

        bool damaged = false;
        if (def_->repair == repair_layer::shield) {
            damaged = current.shield < maximum.shield;
        } else if (def_->repair == repair_layer::armor) {
            damaged = current.armor < maximum.armor;
        }

        const bool wants = can_fire && damaged;
        active = wants && powered;
        cycling = wants;

        cooldown_ = fmaxf(cooldown_ - dt, 0.0f);
        if (wants && cooldown_ <= 0.0f && powered
            && owner_->consume_capacitor(cap_cost)) {
            const float amount = effective_repair();
            if (def_->repair == repair_layer::shield) {
                owner_->repair_shield(amount);
            } else if (def_->repair == repair_layer::armor) {
                owner_->repair_armor(amount);
            }
            cooldown_ = effective_cooldown();
            cycled = true;
        }
    }

    cycling_ = cycling;
    const float cycle_time = effective_cooldown();
    const float cycle_left = (def_->delivery == weapon_delivery::beam)
        ? beam_damage_timer_ : cooldown_;
    cycle_progress_ = (cycle_time > 1e-4f)
        ? 1.0f - clampf(cycle_left / cycle_time, 0.0f, 1.0f)
        : 1.0f;

    const bool heating = overloaded_ && can_fire && active;
    if (heating && cycled) {
        heat_ = fminf(heat_ + kHeatPerCycle, 1.0f);
        if (heat_ >= 1.0f) {
            overloaded_ = false;
            integrity_ = fmaxf(integrity_ - kBurnoutIntegrityLoss, 0.0f);
            online_ = false;
        }
    } else if (!heating) {
        heat_ = fmaxf(heat_ - kHeatDownPerSecond * dt, 0.0f);
    }
}

void weapon_mount::set_preview_scale(float scale, const Vector3& pivot) {
    preview_scale_ = clampf(scale, 0.0f, 1.0f);
    preview_pivot_ = pivot;
}

void weapon_mount::draw(mesh_renderer& renderer, const camera_3d& cam, int window_height) const {
    if (preview_scale_ <= 0.001f) {
        return;
    }

    Matrix base = base_transform_;
    Matrix gun = gun_transform_;
    if (preview_scale_ < 1.0f) {
        Matrix about = MatrixTranslate(
            -preview_pivot_.x, -preview_pivot_.y, -preview_pivot_.z);
        about = MatrixMultiply(
            about, MatrixScale(preview_scale_, preview_scale_, preview_scale_));
        about = MatrixMultiply(
            about,
            MatrixTranslate(preview_pivot_.x, preview_pivot_.y, preview_pivot_.z));
        base = MatrixMultiply(base, about);
        gun = MatrixMultiply(gun, about);
    }

    lit_surface base_surface;
    base_surface.albedo = Color { 48, 52, 60, 255 };
    base_surface.spec_strength = 0.45f;
    base_surface.shininess = 14.0f;
    renderer.draw_lit_mesh(base_mesh_, base, base_surface);

    lit_surface gun_surface;
    gun_surface.albedo = Color { 74, 79, 88, 255 };
    gun_surface.spec_strength = 0.7f;
    gun_surface.shininess = 18.0f;
    renderer.draw_lit_mesh(housing_mesh_, gun, gun_surface);

    if (def_->barrel_count > 0) {
        lit_surface barrel_surface;
        barrel_surface.albedo = Color { 96, 101, 112, 255 };
        barrel_surface.spec_strength = 0.9f;
        barrel_surface.shininess = 20.0f;

        for (const Matrix& local : barrel_locals_) {
            renderer.draw_lit_mesh(barrel_mesh_, MatrixMultiply(local, gun), barrel_surface);
        }
    }

    for (const auto& beam : beams_) {
        beam->draw(cam, window_height);
    }
    for (const auto& entry : shots_) {
        entry.shot->draw(cam, window_height);
    }

    if (impact_time_ < kImpactDuration) {
        const float t = clampf(impact_time_ / kImpactDuration, 0.0f, 1.0f);
        const float radius = fmaxf(def_->projectile_radius * 6.0f, 0.25f) * (1.0f - 0.5f * t);
        const Color color {
            static_cast<unsigned char>(fminf(def_->color.r + 60.0f, 255.0f)),
            static_cast<unsigned char>(fminf(def_->color.g + 60.0f, 255.0f)),
            static_cast<unsigned char>(fminf(def_->color.b + 60.0f, 255.0f)),
            static_cast<unsigned char>(255.0f * (1.0f - t))
        };

        rlDisableDepthMask();
        BeginBlendMode(BLEND_ADDITIVE);
        DrawSphereEx(impact_point_, radius, 6, 8, color);
        EndBlendMode();
        rlEnableDepthMask();
    }
}
