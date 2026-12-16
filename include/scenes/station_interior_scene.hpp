#pragma once

#include <string>

#include "scenes/game_scene.hpp"

// Interior docking bay shown after the station accepts a dock request. The
// player's current ship sits at the origin of a station-built hangar model.
class station_interior_scene: public game_scene {
public:
    station_interior_scene(lighting_system& lights, const std::string& ship_class_id);

    void build(mesh_renderer& renderer) override;

    scene_id id() const override { return scene_id::station_interior; }
    const char* region_name() const override { return "VERGE"; }
    const char* system_name() const override { return "KEPLER"; }
    const char* site_name() const override { return "DOCK"; }

private:
    std::string ship_class_id_;
};
