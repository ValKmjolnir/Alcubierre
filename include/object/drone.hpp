#pragma once

#include <raylib.h>

#include <memory>

#include "combat/targetable.hpp"
#include "drone/drone.hpp"
#include "object/laser_beam.hpp"
#include "object/object.hpp"
#include "ship/ship_class.hpp"

class mesh_renderer;
class model_object;
class ship;
struct asteroid_rock;

enum class drone_task {
    escort,
    engage,
    returning,
    mining,
    hauling
};

// One launched combat drone owned by a ship. Escorts its owner until ordered
// to engage a target ship, then orbits and fires; recall returns it to the bay.
class drone: public object, public targetable {
public:
    drone(mesh_renderer& renderer, const drone_def& def, ship& owner,
          const Vector3& position, float yaw_deg,
          const ship_durability& health, float damage_mult, float speed_mult,
          float hp_mult, float orbit_phase, float mining_yield_mult = 1.0f);
    ~drone() override;

    drone(const drone&) = delete;
    drone& operator=(const drone&) = delete;

    void update(float dt) override;
    void draw(const camera_3d& cam, int window_height) const override;
    void translate(const Vector3& delta) override;
    void set_preview_scale(float scale) override;
    bool blocks_line(const Vector3& from, const Vector3& to) const override;

    target_kind kind() const override { return target_kind::drone; }
    bool destroyed() const override { return health_.structure <= 0.0f; }
    Vector3 aim_point() const override;
    const char* target_name() const override { return def_->name; }
    const char* target_type() const override;
    float marker_length() const override { return length_; }
    float lock_signature_radius() const override {
        return length_ > 1.0f ? length_ * 4.0f : 4.0f;
    }
    ship_relation relation() const override;

    void take_damage(float amount);
    void order_engage(ship& target);
    void order_mine(asteroid_rock& target);
    void order_recall();
    void abandon();

    bool docked() const { return docked_; }
    bool active_combatant() const {
        return !destroyed() && !docked_;
    }
    bool mining_drone() const {
        return def_ && def_->role == drone_role::mining;
    }
    float mine_progress_fraction() const;
    int mining_capacity() const;
    ship_durability health() const { return health_; }
    ship_durability max_health() const { return max_health_; }
    const drone_def& def() const { return *def_; }
    drone_task task() const { return task_; }
    Vector3 position() const { return position_; }
    Vector3 velocity() const { return velocity_; }
    const ship* owner() const { return owner_; }
    const ship* engagement_target() const { return target_; }

private:
    Vector3 orbit_point(const Vector3& center, float radius) const;
    void steer_toward(const Vector3& desired, float dt);

    const drone_def* def_;
    ship* owner_;
    std::unique_ptr<model_object> model_;
    Vector3 position_;
    Vector3 velocity_ {};
    float yaw_deg_;
    float length_;
    ship_durability health_;
    ship_durability max_health_;
    float damage_mult_;
    float speed_mult_;
    float mining_yield_mult_;
    float orbit_phase_;
    float orbit_clock_ = 0.0f;
    float cooldown_ = 0.0f;
    float mine_tick_ = 0.0f;
    float mine_carry_ = 0.0f;
    int carried_ore_ = 0;
    const char* ore_id_ = nullptr;
    drone_task task_ = drone_task::escort;
    ship* target_ = nullptr;
    asteroid_rock* mine_target_ = nullptr;
    bool docked_ = false;
    laser_beam beam_;
};
