#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "reputation/reputation.hpp"
#include "scenes/map_marker.hpp"
#include "scenes/scene.hpp"
#include "scenes/scene_id.hpp"
#include "ship/player_fleet.hpp"
#include "ui/warp_anchor.hpp"

class mesh_renderer;
class ship;
class wreck;
class relic_container;
class drone;
struct drone_def;
struct ship_class_def;
struct asteroid_rock;
class star;
class black_hole;
class light;
class warp_anchor;

class game_scene {
public:
    explicit game_scene(lighting_system& lights);

    virtual ~game_scene();

    virtual void build(mesh_renderer& renderer) = 0;
    virtual void on_warp_start();
    virtual void on_warp_progress(float progress);

    virtual void update(float dt);
    virtual void draw(const camera_3d& camera, int window_height) const;
    virtual Vector2 draw_flares(const camera_3d& camera, int rt_width,
                                int rt_height, int window_height) const;

    void translate(const Vector3& delta);
    void set_preview_mode(bool preview, bool hide_black_hole = false);
    void set_preview_scale(float scale);
    void set_sky_velocity(const Vector3& velocity);
    void set_lights_active(bool active);

    // The system star is a direction, not a scene position; a warp rotates it
    // from the source site's direction to the destination's.
    bool has_star() const { return star_ != nullptr; }
    Vector3 star_direction() const;
    void set_star_direction(const Vector3& direction);

    // The black hole is CYGNUS's sky anchor, the same idea as the star: a
    // direction, not a scene position.
    bool has_black_hole() const { return hole_ != nullptr; }
    black_hole* black_hole_object() const { return hole_; }
    Vector3 black_hole_direction() const;
    void set_black_hole_direction(const Vector3& direction);

    ship* player() const { return player_; }
    void set_ship_destroyed_callback(std::function<void(ship&)> callback) {
        ship_destroyed_callback_ = std::move(callback);
    }
    const std::vector<ship*>& hostiles() const { return hostiles_; }
    const std::vector<ship*>& friendlies() const { return friendlies_; }
    // Re-derive each faction ship's relation from the player's standings and
    // rebuild the hostile/friendly lists used by HUD, picking and AI.
    void apply_reputation(const reputation_state& reputation);
    // One-line debug summary of the unit's AI state (empty when it has none).
    virtual std::string ai_debug_text(const ship* unit) const;
    // Every non-player ship, friends and hostiles; brackets and picking use it.
    const std::vector<ship*>& ships() const { return ships_; }
    const std::vector<asteroid_rock*>& asteroids() const { return asteroids_; }
    const std::vector<wreck*>& wrecks() const { return wrecks_; }
    const std::vector<relic_container*>& containers() const {
        return containers_;
    }
    const std::vector<drone*>& drones() const { return drones_; }
    drone& spawn_drone(const drone_def& def, ship& owner,
                       const Vector3& position, float yaw_deg,
                       const ship_durability& health, float damage_mult,
                       float speed_mult, float hp_mult, float orbit_phase,
                       float mining_yield_mult = 1.0f);
    virtual bool site_complete() const { return false; }
    wreck& add_wreck(const ship_class_def& cls, const Vector3& position,
                     float yaw_deg, std::vector<cargo_entry> cargo,
                     std::vector<cargo_entry> salvage);
    ship& spawn_player_pod(const Vector3& position, float yaw_deg);
    virtual const std::vector<ship*>& lockables() const { return hostiles_; }
    // True when the world ray starts inside or hits a space station hull.
    virtual bool hits_station(const Ray& ray) const;
    // World-space pose of the main station's undock mouth; false without one.
    virtual bool station_dock_exit(Vector3& position, Vector3& forward) const;
    // World-space pose of the open capital berth when one is present.
    virtual bool station_capital_berth(Vector3& position, Vector3& forward) const;
    virtual scene_id id() const = 0;
    const std::vector<warp_anchor>& anchors() const { return anchors_; }
    void set_anchor_position(scene_id destination, const Vector3& position);

    virtual const char* region_name() const { return "VERGE"; }
    virtual const char* system_name() const { return "KEPLER"; }
    virtual const char* site_name() const { return "GRID"; }
    virtual float player_display_scale() const { return 1.0f; }

    // Static markers registered at build time plus the live player and hostile
    // ships. The map is frozen while open, so one snapshot per open is enough.
    std::vector<map_marker> collect_map_markers() const;

protected:
    void add_anchor(const Vector3& position, const char* name,
                    scene_id destination, float display_distance_ly = 0.0f);

    template<typename T, typename... Args>
    T& add_light(Args&&... args) {
        auto ptr = std::make_unique<T>(std::forward<Args>(args)...);
        T& ref = *ptr;
        lights_->add(ptr.get());
        owned_lights_.push_back(std::move(ptr));
        return ref;
    }

    lighting_system* lights_;
    mesh_renderer* renderer_ = nullptr;
    std::vector<std::unique_ptr<light>> owned_lights_;
    scene objects_;
    ship* player_ = nullptr;
    star* star_ = nullptr;
    black_hole* hole_ = nullptr;
    std::vector<ship*> hostiles_;
    std::vector<ship*> friendlies_;
    std::vector<ship*> ships_;
    std::vector<asteroid_rock*> asteroids_;
    std::vector<wreck*> wrecks_;
    std::vector<relic_container*> containers_;
    std::vector<drone*> drones_;
    std::vector<map_marker> map_static_;
    std::vector<warp_anchor> anchors_;
    std::function<void(ship&)> ship_destroyed_callback_;
};
