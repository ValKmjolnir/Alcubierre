#pragma once

#include <vector>

#include "scenes/map_marker.hpp"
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

    virtual const char* region_name() const { return "VERGE"; }
    virtual const char* system_name() const { return "KEPLER"; }
    virtual const char* site_name() const { return "GRID"; }

    // Static markers registered at build time plus the live player and hostile
    // ships. The map is frozen while open, so one snapshot per open is enough.
    std::vector<map_marker> collect_map_markers() const;

protected:
    scene objects_;
    ship* player_ = nullptr;
    std::vector<ship*> hostiles_;
    std::vector<map_marker> map_static_;
};
