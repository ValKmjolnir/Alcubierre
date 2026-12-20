#pragma once

#include "scenes/game_scene.hpp"
#include "scenes/grid_def.hpp"
#include "ship/player_fleet.hpp"

class station_object;

// Builds any site from its grid_def. This is the only scene implementation:
// new grids are new definitions, not new scene classes.
class grid_scene: public game_scene {
public:
    grid_scene(lighting_system& lights, const grid_def& def,
               const player_ship_state* player_state = nullptr);

    void build(mesh_renderer& renderer) override;
    void update(float dt) override;
    bool hits_station(const Ray& ray) const override;
    bool station_dock_exit(Vector3& position, Vector3& forward) const override;
    bool station_capital_berth(Vector3& position, Vector3& forward) const override;

    scene_id id() const override { return def_->id; }
    const char* region_name() const override { return def_->region; }
    const char* system_name() const override { return def_->system; }
    const char* site_name() const override { return def_->site; }

private:
    ship* nearest_opponent(const ship& seeker) const;

    const grid_def* def_;
    bool has_player_state_ = false;
    player_ship_state player_state_;
    std::vector<ship*> engaged_;
    std::vector<station_object*> stations_;
};
