#pragma once

#include "scenes/game_scene.hpp"

class belt_scene: public game_scene {
public:
    explicit belt_scene(lighting_system& lights);

    void build(mesh_renderer& renderer) override;
    scene_id id() const override { return scene_id::belt; }
    const char* site_name() const override { return "BELT"; }
};
