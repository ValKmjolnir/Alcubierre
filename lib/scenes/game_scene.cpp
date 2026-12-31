#include "scenes/game_scene.hpp"

#include <raymath.h>

#include "light_base.hpp"
#include "object/black_hole.hpp"
#include "object/drone.hpp"
#include "object/star.hpp"
#include "object/wreck.hpp"
#include "rendering/mesh_renderer.hpp"
#include "ship/ship.hpp"
#include "ship/ship_class.hpp"

game_scene::game_scene(lighting_system& lights)
    : lights_(&lights)
    , objects_(lights) {}

game_scene::~game_scene() {
    for (const auto& owned : owned_lights_) {
        lights_->remove(owned.get());
    }
}

bool game_scene::hits_station(const Ray& ray) const {
    (void)ray;
    return false;
}

bool game_scene::station_dock_exit(Vector3& position, Vector3& forward) const {
    (void)position;
    (void)forward;
    return false;
}

bool game_scene::station_capital_berth(Vector3& position,
                                        Vector3& forward) const {
    (void)position;
    (void)forward;
    return false;
}

void game_scene::add_anchor(const Vector3& position, const char* name,
                            scene_id destination, float display_distance_ly) {
    anchors_.emplace_back(position, name, destination,
                          Color { 0, 221, 255, 220 }, display_distance_ly);
}

wreck& game_scene::add_wreck(const ship_class_def& cls,
                             const Vector3& position, float yaw_deg,
                             std::vector<cargo_entry> cargo,
                             std::vector<cargo_entry> salvage) {
    auto& added = objects_.add<wreck>(
        *renderer_, cls, position, yaw_deg, std::move(cargo),
        std::move(salvage));
    wrecks_.push_back(&added);
    return added;
}

ship& game_scene::spawn_player_pod(const Vector3& position, float yaw_deg) {
    const ship_class_def* capsule = find_ship_class("capsule");
    auto& pod = objects_.add<ship>(*renderer_, *capsule, position, yaw_deg);
    pod.set_relation(ship_relation::friendly);
    player_ = &pod;
    return pod;
}

drone& game_scene::spawn_drone(const drone_def& def, ship& owner,
                               const Vector3& position, float yaw_deg,
                               const ship_durability& health,
                               float damage_mult, float speed_mult,
                               float hp_mult, float orbit_phase,
                               float mining_yield_mult) {
    auto& added = objects_.add<drone>(
        *renderer_, def, owner, position, yaw_deg, health,
        damage_mult, speed_mult, hp_mult, orbit_phase, mining_yield_mult);
    drones_.push_back(&added);
    return added;
}

std::vector<map_marker> game_scene::collect_map_markers() const {
    std::vector<map_marker> markers = map_static_;

    if (player_) {
        map_marker marker;
        marker.position = player_->position();
        marker.label = "PLAYER";
        marker.kind = map_marker_kind::player;
        marker.yaw_deg = player_->yaw_deg();
        markers.push_back(marker);
    }

    for (const ship* hostile : hostiles_) {
        if (!hostile || hostile->destroyed()) {
            continue;
        }
        map_marker marker;
        marker.position = hostile->position();
        marker.label = hostile->ship_class().name;
        marker.kind = map_marker_kind::hostile;
        marker.yaw_deg = hostile->yaw_deg();
        markers.push_back(marker);
    }

    for (const ship* friendly : friendlies_) {
        if (!friendly || friendly->destroyed()) {
            continue;
        }
        map_marker marker;
        marker.position = friendly->position();
        marker.label = friendly->ship_class().name;
        marker.kind = map_marker_kind::friendly;
        marker.yaw_deg = friendly->yaw_deg();
        markers.push_back(marker);
    }

    return markers;
}

void game_scene::apply_reputation(const reputation_state& reputation) {
    hostiles_.clear();
    friendlies_.clear();
    for (ship* unit : ships_) {
        if (!unit) {
            continue;
        }
        unit->apply_reputation(reputation);
        if (unit->relation() == ship_relation::hostile) {
            hostiles_.push_back(unit);
        } else if (unit->relation() == ship_relation::friendly) {
            friendlies_.push_back(unit);
        }
    }
}

std::string game_scene::ai_debug_text(const ship* unit) const {
    (void)unit;
    return {};
}

void game_scene::update(float dt) {
    objects_.update_all(dt);
}

void game_scene::on_warp_start() {
    objects_.on_warp_start();
}

void game_scene::on_warp_progress(float progress) {
    if (player_ == nullptr) {
        return;
    }

    const Vector3 forward = Vector3Transform(
        Vector3 { 0.0f, 0.0f, -1.0f },
        MatrixRotateY(player_->yaw_deg() * DEG2RAD));
    objects_.on_warp_progress(progress, player_->position(), forward);
}

void game_scene::draw(const camera_3d& camera, int window_height) const {
    objects_.draw_all(camera, window_height);
}

Vector2 game_scene::draw_flares(const camera_3d& camera, int rt_width,
                                int rt_height, int window_height) const {
    return objects_.draw_flares(camera, rt_width, rt_height, window_height);
}

void game_scene::translate(const Vector3& delta) {
    objects_.translate_all(delta);
}

void game_scene::set_anchor_position(scene_id destination,
                                     const Vector3& position) {
    for (warp_anchor& anchor : anchors_) {
        if (anchor.destination() == destination) {
            anchor.set_position(position);
        }
    }
}

void game_scene::set_preview_mode(bool preview, bool hide_black_hole) {
    if (player_) {
        player_->set_visible(!preview);
    }
    // The preview scene is the destination, already built at its own star
    // direction. The active scene's star is rotated there over the spool, so
    // showing this one early would put two stars in the sky.
    if (star_) {
        star_->set_visible(!preview);
    }
    // A hop between two black-hole sites does the same turn on the hole. On
    // the jump the destination is no longer a preview, so always show it.
    if (hole_ && (hide_black_hole || !preview)) {
        hole_->set_visible(!preview);
    }
    objects_.set_flare_sources_visible(!preview);
}

Vector3 game_scene::star_direction() const {
    if (star_) {
        return star_->sky_direction();
    }
    return { 0.0f, 0.0f, 1.0f };
}

void game_scene::set_star_direction(const Vector3& direction) {
    if (star_) {
        star_->set_sky_direction(direction);
    }
}

Vector3 game_scene::black_hole_direction() const {
    if (hole_) {
        return hole_->sky_direction();
    }
    return { 0.0f, 0.0f, 1.0f };
}

void game_scene::set_black_hole_direction(const Vector3& direction) {
    if (hole_) {
        hole_->set_sky_direction(direction);
    }
}

void game_scene::set_preview_scale(float scale) {
    objects_.set_preview_scale(scale);
}

void game_scene::set_sky_velocity(const Vector3& velocity) {
    objects_.set_sky_velocity(velocity);
}

void game_scene::set_lights_active(bool active) {
    objects_.set_lights_active(active);
}
