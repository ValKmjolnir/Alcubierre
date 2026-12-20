#pragma once

#include <string>

#include "scenes/game_scene.hpp"
#include "ship/player_fleet.hpp"

// Interior docking bay shown after the station accepts a dock request. The
// player's current ship sits at the origin of a station-built hangar model.
class station_interior_scene: public game_scene {
public:
    station_interior_scene(lighting_system& lights,
                           const player_ship_state& player_state,
                           const std::string& region,
                           const std::string& system);

    void build(mesh_renderer& renderer) override;

    scene_id id() const override { return scene_id::station_interior; }
    const char* region_name() const override { return region_.c_str(); }
    const char* system_name() const override { return system_.c_str(); }
    const char* site_name() const override { return "DOCK"; }
    float player_display_scale() const override { return display_scale_; }

private:
    player_ship_state player_state_;
    std::string region_;
    std::string system_;
    float display_scale_ = 1.0f;
};
