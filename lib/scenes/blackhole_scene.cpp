#include "scenes/blackhole_scene.hpp"

#include <raymath.h>

#include <cmath>

#include "object/black_hole.hpp"
#include "object/gate_object.hpp"
#include "rendering/mesh_renderer.hpp"
#include "scenes/warp_path.hpp"
#include "ship/ship.hpp"
#include "ship/ship_class.hpp"

namespace {

constexpr Vector3 kBlackHoleDirection { -0.12f, -0.12f, -1.0f };
constexpr float kReturnGateDistance = 1700.0f;
constexpr Vector3 kReturnGatePosition { 0.0f, 0.0f, kReturnGateDistance };

}

blackhole_scene::blackhole_scene(lighting_system& lights)
    : game_scene(lights) {
    add_anchor(
        Vector3Scale(Vector3Normalize(kReturnGatePosition), kWarpRouteDistance),
        "KEPLER", scene_id::gate);
}

void blackhole_scene::build(mesh_renderer& renderer) {
    objects_.add<black_hole>(kBlackHoleDirection);

    objects_.add<gate_object>(renderer, kReturnGatePosition, 180.0f);

    map_static_.push_back(map_marker {
        Vector3 { 0.0f, 0.0f, -3000.0f },
        "BLACK HOLE", map_marker_kind::star, 0.0f });
    map_static_.push_back(map_marker {
        kReturnGatePosition, "STARGATE", map_marker_kind::gate, 0.0f });
    map_static_.push_back(map_marker {
        Vector3 { 0.0f, 0.0f, 20000.0f },
        "KEPLER", map_marker_kind::site, 0.0f });

    const ship_class_def* corvette = find_ship_class("corvette_glb");
    if (!corvette) {
        TraceLog(LOG_FATAL, "unknown ship class corvette_glb");
    }

    auto& player = objects_.add<ship>(
        renderer, *corvette, Vector3 { 0.0f, 0.0f, 0.0f }, 0.0f);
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
