#include "scenes/belt_scene.hpp"

#include <raymath.h>

#include <cmath>

#include "object/asteroid_field.hpp"
#include "object/star.hpp"
#include "rendering/mesh_renderer.hpp"
#include "scenes/system_layout.hpp"
#include "scenes/warp_path.hpp"
#include "ship/ship.hpp"
#include "ship/ship_class.hpp"

belt_scene::belt_scene(lighting_system& lights)
    : game_scene(lights) {
    add_anchor(
        site_anchor_position(scene_id::belt, scene_id::fleet),
        "FLEET", scene_id::fleet);
    add_anchor(
        site_anchor_position(scene_id::belt, scene_id::station),
        "STATION", scene_id::station);
    add_anchor(
        site_anchor_position(scene_id::belt, scene_id::gate),
        "GATE", scene_id::gate);
}

void belt_scene::build(mesh_renderer& renderer) {
    auto& main_star = objects_.add<star>(
        kFleetStarPosition, 255, 190, 155, 255);
    main_star.set_intensity(10.0f);
    main_star.set_scale(1000.0f);

    objects_.add<asteroid_field>(renderer, 0x5eed1234u);

    map_static_.push_back(map_marker {
        kFleetStarPosition, "STAR", map_marker_kind::star, 0.0f });
    map_static_.push_back(map_marker {
        site_map_position(scene_id::belt, scene_id::fleet),
        "FLEET", map_marker_kind::site, 0.0f });
    map_static_.push_back(map_marker {
        site_map_position(scene_id::belt, scene_id::station),
        "STATION", map_marker_kind::site, 0.0f });
    map_static_.push_back(map_marker {
        site_map_position(scene_id::belt, scene_id::gate),
        "GATE", map_marker_kind::site, 0.0f });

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
