#pragma once

#include "scenes/game_scene.hpp"

class station_scene: public game_scene {
public:
    explicit station_scene(lighting_system& lights);

    void build(mesh_renderer& renderer) override;
    scene_id id() const override { return scene_id::station; }
    const char* site_name() const override { return "STATION"; }
};
