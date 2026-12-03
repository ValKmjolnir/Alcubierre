#include "scenes/station_scene.hpp"

#include <raymath.h>

#include <cmath>

#include "object/planet.hpp"
#include "object/star.hpp"
#include "object/station_object.hpp"
#include "rendering/mesh_renderer.hpp"
#include "scenes/system_layout.hpp"
#include "scenes/warp_path.hpp"
#include "ship/ship.hpp"
#include "ship/ship_class.hpp"

station_scene::station_scene(lighting_system& lights)
    : game_scene(lights) {
    add_anchor(
        site_anchor_position(scene_id::station, scene_id::fleet),
        "FLEET", scene_id::fleet);
    add_anchor(
        site_anchor_position(scene_id::station, scene_id::gate),
        "GATE", scene_id::gate);
    add_anchor(
        site_anchor_position(scene_id::station, scene_id::belt),
        "BELT", scene_id::belt);
}

void station_scene::build(mesh_renderer& renderer) {
    auto& main_star = objects_.add<star>(
        kFleetStarPosition, 255, 190, 155, 255);
    main_star.set_intensity(10.0f);
    main_star.set_scale(1000.0f);

    planet_style planet_look;
    planet_look.texture = "assets/planets/gas_giant.png";
    planet_look.albedo = WHITE;
    planet_look.atmosphere = Color { 150, 190, 230, 255 };
    planet_look.sun_color = Color { 255, 190, 155, 255 };
    planet_look.day_seconds = 600.0f;
    planet_look.axial_tilt_degrees = 20.0f;

    const Vector3 station_position = Vector3Scale(
        kWarpDirection, kWarpArrivalDistance);
    const Vector3 station_side {
        -kWarpDirection.z, 0.0f, kWarpDirection.x
    };
    const Vector3 planet_offset = Vector3Add(
        Vector3Scale(kWarpDirection, 8000.0f),
        Vector3Scale(station_side, 4500.0f));
    const Vector3 planet_position = Vector3Add(
        Vector3Add(station_position, Vector3 { 0.0f, -2500.0f, 0.0f }),
        planet_offset);
    objects_.add<planet>(
        planet_position,
        Vector3Normalize(kFleetStarPosition),
        2600.0f, planet_look);

    objects_.add<station_object>(
        renderer, station_position, kWarpStationYawDeg);

    map_static_.push_back(map_marker {
        kFleetStarPosition, "STAR", map_marker_kind::star, 0.0f });
    map_static_.push_back(map_marker {
        planet_position, "PLANET", map_marker_kind::planet, 0.0f });
    map_static_.push_back(map_marker {
        station_position, "STATION", map_marker_kind::station, 0.0f });
    map_static_.push_back(map_marker {
        site_map_position(scene_id::station, scene_id::fleet),
        "FLEET", map_marker_kind::site, 0.0f });
    map_static_.push_back(map_marker {
        site_map_position(scene_id::station, scene_id::gate),
        "GATE", map_marker_kind::site, 0.0f });
    map_static_.push_back(map_marker {
        site_map_position(scene_id::station, scene_id::belt),
        "BELT", map_marker_kind::site, 0.0f });

    const ship_class_def* corvette = find_ship_class("corvette_glb");
    if (!corvette) {
        TraceLog(LOG_FATAL, "unknown ship class corvette_glb");
    }

    const float arrival_yaw = atan2f(-kWarpDirection.x, -kWarpDirection.z) * RAD2DEG;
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
