#include "scenes/gate_scene.hpp"

#include <raymath.h>

#include <cmath>

#include "object/gate_object.hpp"
#include "object/star.hpp"
#include "rendering/mesh_renderer.hpp"
#include "scenes/system_layout.hpp"
#include "scenes/warp_path.hpp"
#include "ship/ship.hpp"
#include "ship/ship_class.hpp"

namespace {

constexpr float kGateDistance = 1200.0f;
constexpr Vector3 kGatePosition { 0.0f, -55.0f, -kGateDistance };
constexpr float kGateYawDeg = 0.0f;

}

gate_scene::gate_scene(lighting_system& lights)
    : game_scene(lights) {
    add_anchor(
        site_anchor_position(scene_id::gate, scene_id::fleet),
        "FLEET", scene_id::fleet);
    add_anchor(
        site_anchor_position(scene_id::gate, scene_id::station),
        "STATION", scene_id::station);
    add_anchor(
        site_anchor_position(scene_id::gate, scene_id::belt),
        "BELT", scene_id::belt);
    add_anchor(
        Vector3Scale(Vector3Normalize(kGatePosition), kWarpRouteDistance),
        "CYGNUS", scene_id::blackhole);
}

void gate_scene::build(mesh_renderer& renderer) {
    auto& main_star = objects_.add<star>(
        kFleetStarPosition, 255, 190, 155, 255);
    main_star.set_intensity(10.0f);
    main_star.set_scale(1000.0f);

    objects_.add<gate_object>(renderer, kGatePosition, kGateYawDeg);

    map_static_.push_back(map_marker {
        kFleetStarPosition, "STAR", map_marker_kind::star, 0.0f });
    map_static_.push_back(map_marker {
        kGatePosition, "STARGATE", map_marker_kind::gate, 0.0f });
    map_static_.push_back(map_marker {
        site_map_position(scene_id::gate, scene_id::fleet),
        "FLEET", map_marker_kind::site, 0.0f });
    map_static_.push_back(map_marker {
        site_map_position(scene_id::gate, scene_id::station),
        "STATION", map_marker_kind::site, 0.0f });
    map_static_.push_back(map_marker {
        site_map_position(scene_id::gate, scene_id::belt),
        "BELT", map_marker_kind::site, 0.0f });

    const ship_class_def* corvette = find_ship_class("corvette_glb");
    if (!corvette) {
        TraceLog(LOG_FATAL, "unknown ship class corvette_glb");
    }

    const float arrival_yaw = 0.0f;
    auto& player = objects_.add<ship>(
        renderer, *corvette, Vector3 { 0.0f, 0.0f, 0.0f }, arrival_yaw);
    player_ = &player;

    if (const weapon_def* weapon = find_weapon("pulse_laser_s")) {
        player.install_weapon(0, *weapon);
    }
    if (const weapon_def* weapon = find_weapon("autocannon_s")) {
        player.install_weapon(1, *weapon);
    }
    if (const weapon_def* weapon = find_weapon("shield_restorer_s")) {
        player.install_weapon(2, *weapon);
    }
    if (const weapon_def* weapon = find_weapon("armor_repairer_s")) {
        player.install_weapon(3, *weapon);
    }
}
