#include "object/drone.hpp"

#include <raylib.h>
#include <raymath.h>

#include <algorithm>
#include <cmath>

#include "combat/combat_feed.hpp"
#include "object/asteroid_field.hpp"
#include "object/model_object.hpp"
#include "rendering/mesh_renderer.hpp"
#include "ship/ore_def.hpp"
#include "ship/ship.hpp"

namespace {

constexpr float kOrbitAngularSpeed = 1.25f;
constexpr float kMineTickSeconds = 1.0f;
constexpr float kDockScale = 0.5f;
constexpr float kDockMinRadius = 12.0f;
constexpr float kMinSpeed = 0.05f;

}

drone::drone(mesh_renderer& renderer, const drone_def& def, ship& owner,
             const Vector3& position, float yaw_deg,
             const ship_durability& health, float damage_mult,
             float speed_mult, float hp_mult, float orbit_phase,
             float mining_yield_mult)
    : def_(&def)
    , owner_(&owner)
    , position_(position)
    , yaw_deg_(yaw_deg)
    , length_(def.model_length)
    , damage_mult_(damage_mult)
    , speed_mult_(speed_mult)
    , mining_yield_mult_(mining_yield_mult)
    , orbit_phase_(orbit_phase) {
    max_health_.shield = def.shield * hp_mult;
    max_health_.armor = def.armor * hp_mult;
    max_health_.structure = def.structure * hp_mult;
    health_.shield = Clamp(health.shield, 0.0f, max_health_.shield);
    health_.armor = Clamp(health.armor, 0.0f, max_health_.armor);
    health_.structure = Clamp(health.structure, 0.0f, max_health_.structure);
    if (def.model_path && def.model_path[0] != '\0'
        && def.model_length > 0.0f) {
        model_ = std::make_unique<model_object>(
            renderer, def.model_path, def.model_length, position, yaw_deg);
    }
    beam_.set_active(true);
    beam_.set_firing(false);
    if (def.role == drone_role::mining) {
        beam_.set_color(110, 255, 205, 235);
        beam_.set_width(0.05f);
        beam_.set_pulse_speed(4.0f);
    } else {
        beam_.set_color(160, 225, 255, 235);
        beam_.set_width(0.035f);
    }
    beam_.set_intensity(1.0f);
    beam_.set_pulse_enabled(true);
    if (def.role != drone_role::mining) {
        beam_.set_pulse_speed(14.0f);
    }
}

drone::~drone() = default;

Vector3 drone::aim_point() const {
    return Vector3Add(position_, Vector3 { 0.0f, length_ * 0.05f, 0.0f });
}

const char* drone::target_type() const {
    return "DRONE";
}

ship_relation drone::relation() const {
    return owner_ ? owner_->relation() : ship_relation::neutral;
}

Vector3 drone::orbit_point(const Vector3& center, float radius) const {
    const float angle = orbit_phase_ + orbit_clock_ * kOrbitAngularSpeed;
    const float height = radius * 0.12f * sinf(angle * 1.7f + orbit_phase_);
    return {
        center.x + cosf(angle) * radius,
        center.y + height,
        center.z + sinf(angle) * radius
    };
}

void drone::steer_toward(const Vector3& desired, float dt) {
    const Vector3 offset = Vector3Subtract(desired, position_);
    const float distance = Vector3Length(offset);
    const float max_speed = def_->max_speed * speed_mult_;
    Vector3 desired_velocity {};
    if (distance > 0.15f) {
        const float slow = Clamp(distance / 8.0f, 0.15f, 1.0f);
        desired_velocity = Vector3Scale(
            Vector3Scale(offset, 1.0f / distance), max_speed * slow);
    }
    const Vector3 delta = Vector3Subtract(desired_velocity, velocity_);
    const float step = def_->acceleration * speed_mult_ * dt;
    const float delta_length = Vector3Length(delta);
    if (delta_length <= step) {
        velocity_ = desired_velocity;
    } else {
        velocity_ = Vector3Add(
            velocity_, Vector3Scale(delta, step / delta_length));
    }
    position_ = Vector3Add(position_, Vector3Scale(velocity_, dt));
    if (Vector3Length(velocity_) > kMinSpeed) {
        yaw_deg_ = atan2f(-velocity_.x, -velocity_.z) * RAD2DEG;
    }
    if (model_) {
        model_->set_pose(position_, yaw_deg_);
    }
}

void drone::update(float dt) {
    beam_.update(dt);
    if (docked_ || destroyed()) {
        beam_.set_firing(false);
        return;
    }
    orbit_clock_ += dt;
    cooldown_ = fmaxf(cooldown_ - dt, 0.0f);
    health_.shield = fminf(
        health_.shield + def_->shield_regen * dt, max_health_.shield);

    if (!owner_ || owner_->destroyed()) {
        task_ = drone_task::escort;
        target_ = nullptr;
        mine_target_ = nullptr;
        carried_ore_ = 0;
        ore_id_ = nullptr;
        beam_.set_firing(false);
        return;
    }

    if (task_ == drone_task::engage) {
        if (!target_ || target_->destroyed()) {
            target_ = nullptr;
            task_ = drone_task::escort;
        }
    }

    if (task_ == drone_task::returning) {
        beam_.set_firing(false);
        const Vector3 center = owner_->position();
        const float dock_radius = fmaxf(
            owner_->ship_class().length * kDockScale, kDockMinRadius);
        const float closing_overshoot = Vector3Length(velocity_) * dt * 2.0f;
        if (Vector3Distance(position_, center)
            <= dock_radius + closing_overshoot) {
            if (carried_ore_ > 0 && ore_id_) {
                owner_->deliver_ore(ore_id_, carried_ore_);
            }
            carried_ore_ = 0;
            ore_id_ = nullptr;
            mine_target_ = nullptr;
            docked_ = true;
            velocity_ = {};
            if (model_) {
                model_->set_pose(position_, yaw_deg_);
            }
            return;
        }
        steer_toward(center, dt);
        return;
    }

    if (task_ == drone_task::mining) {
        if (!def_ || def_->role != drone_role::mining
            || def_->mining_yield <= 0.0f
            || def_->mining_cycle_seconds <= 0.0f
            || !mine_target_) {
            mine_target_ = nullptr;
            mine_tick_ = 0.0f;
            mine_carry_ = 0.0f;
            task_ = carried_ore_ > 0 ? drone_task::hauling
                                     : drone_task::escort;
            beam_.set_firing(false);
            return;
        }
        if (mine_target_->destroyed()) {
            mine_tick_ = 0.0f;
            mine_carry_ = 0.0f;
            if (carried_ore_ > 0) {
                task_ = drone_task::hauling;
            } else {
                mine_target_ = nullptr;
                task_ = drone_task::escort;
            }
            beam_.set_firing(false);
            return;
        }
        const Vector3 center = mine_target_->aim_point();
        const float rock_radius = mine_target_->marker_length() * 0.5f;
        const float radius = rock_radius + def_->orbit_radius * 0.5f;
        const float distance = Vector3Distance(position_, center);
        if (distance <= def_->weapon_range + rock_radius) {
            steer_toward(orbit_point(center, radius), dt);
            beam_.set_positions(aim_point(), center);
            beam_.set_firing(true);
            mine_tick_ += dt;
            if (mine_tick_ >= kMineTickSeconds) {
                const float elapsed = mine_tick_;
                mine_tick_ = 0.0f;
                const int capacity = mining_capacity();
                if (capacity <= 0 || carried_ore_ >= capacity) {
                    beam_.set_firing(false);
                    task_ = drone_task::hauling;
                    return;
                }
                const float rate = def_->mining_yield
                    / def_->mining_cycle_seconds;
                float pending =
                    mine_carry_ + rate * mining_yield_mult_ * elapsed;
                int want = int(floorf(pending));
                mine_carry_ = pending - float(want);
                want = std::min(want, capacity - carried_ore_);
                const char* id = ore_for(mine_target_->ore)->id;
                if (want > 0 && carried_ore_ > 0 && ore_id_
                    && !TextIsEqual(ore_id_, id)) {
                    beam_.set_firing(false);
                    task_ = drone_task::hauling;
                    return;
                }
                const int extracted =
                    want > 0 ? mine_target_->extract_ore(want) : 0;
                if (extracted > 0) {
                    ore_id_ = id;
                    carried_ore_ += extracted;
                }
                if (mine_target_->destroyed()) {
                    beam_.set_firing(false);
                    if (carried_ore_ > 0) {
                        task_ = drone_task::hauling;
                    } else {
                        mine_target_ = nullptr;
                        task_ = drone_task::escort;
                    }
                } else if (carried_ore_ >= capacity) {
                    beam_.set_firing(false);
                    task_ = drone_task::hauling;
                }
            }
        } else {
            beam_.set_firing(false);
            steer_toward(orbit_point(center, radius), dt);
        }
        return;
    }

    if (task_ == drone_task::hauling) {
        beam_.set_firing(false);
        const Vector3 center = owner_->position();
        const float dock_radius = fmaxf(
            owner_->ship_class().length * kDockScale, kDockMinRadius);
        const float closing_overshoot = Vector3Length(velocity_) * dt * 2.0f;
        if (Vector3Distance(position_, center)
            <= dock_radius + closing_overshoot) {
            if (carried_ore_ > 0 && ore_id_) {
                owner_->deliver_ore(ore_id_, carried_ore_);
            }
            carried_ore_ = 0;
            ore_id_ = nullptr;
            if (mine_target_ && !mine_target_->destroyed()) {
                task_ = drone_task::mining;
                mine_tick_ = 0.0f;
                mine_carry_ = 0.0f;
            } else {
                mine_target_ = nullptr;
                task_ = drone_task::escort;
            }
            return;
        }
        steer_toward(center, dt);
        return;
    }

    if (task_ == drone_task::escort) {
        beam_.set_firing(false);
        const Vector3 center = owner_->position();
        const float radius = def_->orbit_radius
            + owner_->ship_class().length * 0.55f;
        steer_toward(orbit_point(center, radius), dt);
        return;
    }

    if (task_ == drone_task::engage && target_) {
        const Vector3 target_point = target_->aim_point();
        const float distance = Vector3Distance(position_, target_point);
        const bool in_range = distance <= def_->weapon_range;
        if (in_range) {
            const float radius = def_->orbit_radius
                + target_->marker_length() * 0.55f;
            steer_toward(orbit_point(target_point, radius), dt);
            beam_.set_positions(aim_point(), target_point);
            beam_.set_firing(true);
            if (cooldown_ <= 0.0f) {
                cooldown_ = def_->cooldown;
                const combat_damage_roll roll =
                    roll_combat_damage(def_->damage * damage_mult_);
                if (target_->kind() == target_kind::ship) {
                    static_cast<ship*>(target_)->record_attacker(this);
                }
                target_->take_damage(roll.damage);
                combat_feed& feed = combat_feed::singleton();
                combat_hit hit;
                hit.attacker_entity = this;
                hit.attacker_label = def_->name;
                hit.attacker_player_owned = feed.player() == owner_;
                hit.victim = target_;
                hit.victim_player_owned = feed.player() == target_;
                hit.damage = roll.damage;
                hit.quality = roll.quality;
                feed.report(hit);
                beam_.trigger_flash();
            }
        } else {
            beam_.set_firing(false);
            steer_toward(target_point, dt);
        }
    }
}

void drone::draw(const camera_3d& cam, int window_height) const {
    if (docked_ || destroyed()) {
        return;
    }
    if (model_) {
        model_->draw(cam, window_height);
    }
    beam_.draw(cam, window_height);
}

void drone::translate(const Vector3& delta) {
    position_ = Vector3Add(position_, delta);
    if (model_) {
        model_->set_pose(position_, yaw_deg_);
    }
}

void drone::set_preview_scale(float scale) {
    if (model_) {
        model_->set_preview_scale(scale);
    }
}

bool drone::blocks_line(const Vector3& from, const Vector3& to) const {
    if (docked_ || destroyed() || !model_) {
        return false;
    }
    return model_->blocks_line(from, to);
}

void drone::take_damage(float amount) {
    if (docked_ || destroyed()) {
        return;
    }
    float remaining = fmaxf(amount, 0.0f);
    const float shield_absorbed = fminf(health_.shield, remaining);
    health_.shield -= shield_absorbed;
    remaining -= shield_absorbed;
    const float armor_absorbed = fminf(health_.armor, remaining);
    health_.armor -= armor_absorbed;
    remaining -= armor_absorbed;
    health_.structure -= fminf(health_.structure, remaining);
    if (destroyed()) {
        beam_.set_firing(false);
    }
}

void drone::order_engage(ship& target) {
    if (docked_ || destroyed() || target.destroyed()
        || !def_ || def_->role != drone_role::combat) {
        return;
    }
    target_ = &target;
    task_ = drone_task::engage;
    cooldown_ = 0.0f;
}

void drone::order_mine(asteroid_rock& target) {
    if (docked_ || destroyed() || target.destroyed()
        || !def_ || def_->role != drone_role::mining) {
        return;
    }
    target_ = nullptr;
    mine_target_ = &target;
    if (task_ != drone_task::hauling) {
        task_ = drone_task::mining;
        mine_tick_ = 0.0f;
        mine_carry_ = 0.0f;
    }
    beam_.set_firing(false);
}

int drone::mining_capacity() const {
    if (!def_ || def_->mining_yield <= 0.0f) {
        return 0;
    }
    const int capacity = int(lroundf(
        def_->mining_yield * mining_yield_mult_));
    return capacity > 0 ? capacity : 1;
}

float drone::mine_progress_fraction() const {
    if (task_ != drone_task::mining && task_ != drone_task::hauling) {
        return 0.0f;
    }
    const int capacity = mining_capacity();
    if (capacity <= 0) {
        return 0.0f;
    }
    return Clamp(float(carried_ore_) / float(capacity), 0.0f, 1.0f);
}

void drone::order_recall() {
    if (docked_ || destroyed()) {
        return;
    }
    target_ = nullptr;
    mine_target_ = nullptr;
    mine_tick_ = 0.0f;
    mine_carry_ = 0.0f;
    task_ = drone_task::returning;
    beam_.set_firing(false);
}

void drone::abandon() {
    target_ = nullptr;
    mine_target_ = nullptr;
    carried_ore_ = 0;
    ore_id_ = nullptr;
    docked_ = true;
    beam_.set_firing(false);
}
