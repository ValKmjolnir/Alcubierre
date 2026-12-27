#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "combat/target_lock.hpp"
#include "combat/targetable.hpp"
#include "combat/weapon_def.hpp"
#include "object/object.hpp"
#include "ship/explosion_burst.hpp"
#include "ship/shield_bubble.hpp"
#include "reputation/reputation.hpp"
#include "ship/ship_class.hpp"
#include "ship/ship_relation.hpp"
#include "skills/skill.hpp"

class mesh_renderer;
class weapon_mount;
class ship;

enum class nav_mode {
    idle,
    fly_to,
    approach,
    orbit,
    keep_range
};

struct nav_command {
    nav_mode mode = nav_mode::idle;
    Vector3 point {};
    const targetable* target = nullptr;
    float range = 0.0f;
};

// Runtime hull: a ship class definition, current durability and the weapons
// actually fitted to its hardpoints.
class ship: public object, public targetable {
public:
    ship(mesh_renderer& renderer, const ship_class_def& cls, const Vector3& position,
         float yaw_deg = 0.0f);
    ~ship() override;

    ship(const ship&) = delete;
    ship& operator=(const ship&) = delete;

    void update(float dt) override;
    void draw(const camera_3d& cam, int window_height) const override;
    void set_preview_scale(float scale) override;
    bool blocks_line(const Vector3& from, const Vector3& to) const override;
    bool hull_half_extents(Vector3& half_extents) const override;
    float camera_min_distance() const;

    const ship_class_def& ship_class() const { return *class_; }
    Vector3 position() const { return position_; }
    float yaw_deg() const { return yaw_deg_; }
    Vector3 aim_point() const override;
    Matrix model_matrix() const;

    void set_position(const Vector3& position);
    void translate(const Vector3& delta) override;
    void set_yaw_deg(float yaw_deg);
    bool align_yaw_to(float target_yaw_deg, float max_turn_deg_per_sec, float dt);

    void order_fly_to(const Vector3& point);
    void order_approach(const targetable& target);
    void order_orbit(const targetable& target);
    void order_orbit(const targetable& target, float range);
    void order_keep_at_range(const targetable& target);
    void order_keep_at_range(const targetable& target, float range);
    void order_align_to(const targetable& target);
    void order_stop();
    void halt_navigation();

    nav_mode navigation_mode() const { return nav_.mode; }
    const nav_command& navigation() const { return nav_; }
    Vector3 velocity() const { return velocity_; }

    void aim_at(const Vector3& world_point);
    void aim_at(targetable& target);
    void clear_aim();
    void clear_targets();
    void clear_lock_on(const targetable* target);
    void record_attacker(const targetable* attacker);
    const targetable* recent_attacker() const {
        return attacker_memory_ > 0.0f ? last_attacker_ : nullptr;
    }
    void set_warping(bool warping) { warping_ = warping; }
    virtual bool warping() const { return warping_; }

    // Outbound locks: a ship may hold several at once, each acquiring on its
    // own timer. Weapons only open fire on a target whose lock has completed.
    int lock_count() const { return static_cast<int>(locks_.size()); }
    const targetable* lock_target(int index) const;
    float lock_progress(int index) const;
    bool lock_complete(int index) const;
    bool is_locking(const targetable* target) const;
    bool is_locked(const targetable* target) const;
    float lock_progress(const targetable* target) const;

    bool install_weapon(int slot_index, const weapon_def& def);
    void remove_weapon(int slot_index);
    void apply_loadout(const std::vector<std::string>& weapons);
    int hardpoint_count() const { return static_cast<int>(class_->hardpoints.size()); }
    weapon_mount* mount_at(int slot_index);
    const weapon_mount* mount_at(int slot_index) const;

    const ship_durability& health() const { return health_; }
    const ship_durability& max_health() const { return class_->durability; }
    bool shield_impact(const Vector3& from, const Vector3& to, Vector3& out) const;
    void take_damage(float amount);
    void take_damage(float amount, const Vector3& impact_world);
    void repair_shield(float amount);
    void repair_armor(float amount);
    bool destroyed() const override { return health_.structure <= 0.0f; }

    float capacitor() const { return capacitor_; }
    float capacitor_max() const {
        return class_->capacitor * bonuses_.capacitor_capacity_mult;
    }
    bool consume_capacitor(float amount);

    void set_skill_bonuses(const skill_bonuses& bonuses);
    float mining_yield_multiplier() const {
        return bonuses_.mining_yield_mult;
    }
    float weapon_damage_multiplier() const {
        return bonuses_.weapon_damage_mult;
    }
    float repair_multiplier() const { return bonuses_.repair_mult; }

    virtual ship_runtime_state runtime_state() const;
    virtual void write_runtime_state(ship_runtime_state& state) const;
    virtual void restore_runtime_state(const ship_runtime_state& state);

    ship_relation relation() const override { return relation_; }
    void set_relation(ship_relation relation) {
        base_relation_ = relation;
        relation_ = relation;
    }
    ship_relation base_relation() const { return base_relation_; }
    faction_id faction() const { return faction_; }
    void set_faction(faction_id faction) { faction_ = faction; }
    void apply_reputation(const reputation_state& reputation) {
        relation_ = reputation_ship_relation(
            reputation, faction_, base_relation_);
    }

    const targetable* current_target() const { return target_entity_; }

    bool has_mining_weapon() const;
    void set_ore_callback(std::function<void(const char*, int)> callback) {
        ore_callback_ = std::move(callback);
    }
    void deliver_ore(const char* ore_id, int amount);

    target_kind kind() const override { return target_kind::ship; }
    const char* target_name() const override;
    const char* target_type() const override;
    float marker_length() const override { return class_->length; }
    float lock_signature_radius() const override {
        return class_->signature_radius;
    }

protected:
    void set_position_unsynced(const Vector3& position);
    bool align_yaw_to_unsynced(float target_yaw_deg,
                               float max_turn_deg_per_sec, float dt);

private:
    struct outgoing_lock {
        targetable* target = nullptr;
        target_lock timer;
    };

    struct death_anim {
        bool started = false;
        float time = 0.0f;
        Vector3 position { 0.0f, 0.0f, 0.0f };
    };

    int lock_index(const targetable* target) const;
    void apply_yaw_deg(float yaw_deg);
    void sync_mounts();
    void remove_dead_locks();
    void update_navigation(float dt);
    void draw_hull(const camera_3d& cam, int window_height) const;
    void draw_death(const camera_3d& cam, int window_height) const;

    mesh_renderer* renderer_;
    const ship_class_def* class_;
    Vector3 position_;
    float yaw_deg_;
    Vector3 velocity_ {};
    nav_command nav_;
    ship_durability health_;
    std::unique_ptr<object> hull_;
    shield_bubble shield_;
    explosion_burst burst_;
    std::vector<std::unique_ptr<weapon_mount>> mounts_;
    Vector3 target_ { 0.0f, 0.0f, 0.0f };
    bool has_target_ = false;
    targetable* target_entity_ = nullptr;
    const targetable* last_attacker_ = nullptr;
    float attacker_memory_ = 0.0f;
    std::vector<outgoing_lock> locks_;
    bool warping_ = false;
    std::function<void(const char*, int)> ore_callback_;
    float preview_scale_ = 1.0f;
    float capacitor_ = 0.0f;
    skill_bonuses bonuses_;
    ship_relation relation_ = ship_relation::hostile;
    ship_relation base_relation_ = ship_relation::hostile;
    faction_id faction_ = faction_id::none;
    unsigned int debris_seed_ = 1;
    death_anim death_;
};
