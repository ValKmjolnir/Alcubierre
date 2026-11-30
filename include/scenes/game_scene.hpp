#pragma once

#include <vector>

#include "scenes/scene.hpp"

class mesh_renderer;
class ship;
class warp_anchor;

class game_scene {
public:
    explicit game_scene(lighting_system& lights);

    virtual ~game_scene() = default;

    virtual void build(mesh_renderer& renderer) = 0;
    virtual void on_warp_start();
    virtual void on_warp_progress(float progress);

    virtual void update(float dt);
    virtual void draw(const camera_3d& camera, int window_height) const;
    virtual Vector2 draw_flares(const camera_3d& camera, int rt_width,
                                int rt_height, int window_height) const;

    void translate(const Vector3& delta);
    void set_preview_mode(bool preview);
    void set_preview_scale(float scale);
    void set_lights_active(bool active);

    ship* player() const { return player_; }
    const std::vector<ship*>& hostiles() const { return hostiles_; }
    virtual const std::vector<ship*>& lockables() const { return hostiles_; }
    virtual const warp_anchor* anchor() const { return nullptr; }
    virtual bool warp_to_fleet() const { return false; }

protected:
    scene objects_;
    ship* player_ = nullptr;
    std::vector<ship*> hostiles_;
};
