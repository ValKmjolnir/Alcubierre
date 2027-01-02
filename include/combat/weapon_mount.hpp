#pragma once

#include <raylib.h>

#include <memory>
#include <vector>

#include "camera.hpp"
#include "combat/combat_feed.hpp"
#include "combat/targetable.hpp"
#include "combat/weapon_def.hpp"
#include "ship/ship_class.hpp"

class mesh_renderer;
class laser_beam;
class projectile;
class ship;
class drone;
struct asteroid_rock;

// Runtime instance of one fitted weapon: owns its turret meshes, its aim
// solution and the beam/projectile effects it spawns.
class weapon_mount {
public:
    weapon_mount(const weapon_def& def, const hardpoint_def& slot);
    ~weapon_mount();

    weapon_mount(const weapon_mount&) = delete;
    weapon_mount& operator=(const weapon_mount&) = delete;

    const weapon_def& def() const { return *def_; }
    const hardpoint_def& slot() const { return *slot_; }

    void set_owner(ship& owner) { owner_ = &owner; }

    void set_target(const Vector3& world_point);
    void set_target(targetable& target);
    void clear_target();

    void update(float dt, const Matrix& ship_model);
    void sync_pose(const Matrix& ship_model);
    void set_preview_scale(float scale, const Vector3& pivot);
    void draw(mesh_renderer& renderer, const camera_3d& cam, int window_height) const;

    bool online() const { return online_; }
    bool overloaded() const { return overloaded_; }
    bool cycling() const { return cycling_; }
    float cycle_progress() const { return cycle_progress_; }
    float heat() const { return heat_; }
    float integrity() const { return integrity_; }
    bool burned_out() const { return integrity_ <= 0.0f; }

    void toggle_online();
    void toggle_overload();

    weapon_runtime_state runtime_state() const;
    void restore_runtime_state(const weapon_runtime_state& state);

private:
    void update_transforms(const Matrix& ship_model, bool& in_arc);
    Vector3 fire_direction() const;
    Vector3 muzzle_position(int barrel) const;
    float effective_damage() const;
    float effective_cooldown() const;
    float effective_repair() const;
    ship* target_ship() const;
    asteroid_rock* target_asteroid() const;
    drone* target_drone() const;
    void report_hit(const combat_damage_roll& roll, targetable* target) const;

    const weapon_def* def_;
    const hardpoint_def* slot_;
    ship* owner_ = nullptr;

    Vector3 target_ { 0.0f, 0.0f, 0.0f };
    bool has_target_ = false;
    targetable* target_entity_ = nullptr;
    float cooldown_ = 0.0f;
    float beam_damage_timer_ = 0.0f;

    bool online_ = true;
    bool overloaded_ = false;
    bool cycling_ = false;
    float cycle_progress_ = 0.0f;
    float heat_ = 0.0f;
    float integrity_ = 1.0f;

    Vector3 impact_point_ { 0.0f, 0.0f, 0.0f };
    float impact_time_ = 1.0f;

    Matrix base_transform_ {};
    Matrix gun_transform_ {};
    float preview_scale_ = 1.0f;
    Vector3 preview_pivot_ {};

    Mesh base_mesh_ {};
    Mesh housing_mesh_ {};
    Mesh barrel_mesh_ {};
    bool meshes_ready_ = false;
    std::vector<Vector3> barrel_offsets_;
    std::vector<Matrix> barrel_locals_;

    struct shot_entry {
        std::unique_ptr<projectile> shot;
        targetable* target = nullptr;
    };

    std::vector<std::unique_ptr<laser_beam>> beams_;
    std::vector<shot_entry> shots_;
};
