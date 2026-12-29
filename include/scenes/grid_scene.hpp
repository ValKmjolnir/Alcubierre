#pragma once

#include <string>

#include "ai/ship_ai.hpp"
#include "combat/targetable.hpp"
#include "scenes/game_scene.hpp"
#include "scenes/grid_def.hpp"
#include "scenes/site_state.hpp"
#include "ship/player_fleet.hpp"

class station_object;
class asteroid_field;

// Builds any site from its grid_def. This is the only scene implementation:
// new grids are new definitions, not new scene classes.
class grid_scene: public game_scene {
public:
    grid_scene(lighting_system& lights, const grid_def& def,
               const player_ship_state* player_state = nullptr,
               site_state_store* site_states = nullptr);

    void build(mesh_renderer& renderer) override;
    void update(float dt) override;
    bool hits_station(const Ray& ray) const override;
    bool station_dock_exit(Vector3& position, Vector3& forward) const override;
    bool station_capital_berth(Vector3& position, Vector3& forward) const override;

    // Runtime spawn used by test/debug tooling; shares the normal ship build path.
    ship* spawn_ship(const grid_ship_spec& spec);

    bool site_complete() const override;
    std::string ai_debug_text(const ship* unit) const override;
    scene_id id() const override { return def_->id; }
    const char* region_name() const override { return def_->region; }
    const char* system_name() const override { return def_->system; }
    const char* site_name() const override { return def_->site; }

private:
    struct ship_ai_runtime {
        ship_ai_profile profile;
        ship_ai_state state;
        ship_ai_order applied_order = ship_ai_order::none;
        const targetable* applied_target = nullptr;
        float applied_range = 0.0f;
        bool active = false;
    };

    ship* add_ship_unit(const grid_ship_spec& spec,
                        const ship_runtime_state* saved_state,
                        bool restore_aim);
    targetable* nearest_opponent(const ship& seeker) const;
    bool is_valid_opponent(const ship& seeker,
                           const targetable* candidate) const;
    float max_weapon_range(const ship& unit) const;

    const grid_def* def_;
    bool has_player_state_ = false;
    player_ship_state player_state_;
    std::vector<ship*> engaged_;
    std::vector<station_object*> stations_;
    std::vector<asteroid_field*> fields_;
    std::vector<ship*> site_ships_;
    std::vector<float> ship_respawn_timers_;
    std::vector<ship_ai_runtime> ship_ai_;
    std::vector<ship*> wreck_spawned_;
    unsigned int wreck_seed_ = 1;
    site_state_store* site_states_ = nullptr;
};
