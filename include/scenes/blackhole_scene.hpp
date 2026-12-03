#pragma once

#include "scenes/game_scene.hpp"

class blackhole_scene: public game_scene {
public:
    explicit blackhole_scene(lighting_system& lights);

    void build(mesh_renderer& renderer) override;
    scene_id id() const override { return scene_id::blackhole; }
    const char* system_name() const override { return "CYGNUS"; }
    const char* site_name() const override { return "GATE"; }
};
