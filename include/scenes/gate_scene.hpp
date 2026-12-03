#pragma once

#include "scenes/game_scene.hpp"

class gate_scene: public game_scene {
public:
    explicit gate_scene(lighting_system& lights);

    void build(mesh_renderer& renderer) override;
    scene_id id() const override { return scene_id::gate; }
    const char* site_name() const override { return "GATE"; }
};
