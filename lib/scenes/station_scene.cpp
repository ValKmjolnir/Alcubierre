#include "scenes/station_scene.hpp"

#include <raymath.h>

#include <cmath>

#include "object/planet.hpp"
#include "object/star.hpp"
#include "object/station_object.hpp"
#include "rendering/mesh_renderer.hpp"
#include "scenes/scene_rebase.hpp"
#include "scenes/warp_path.hpp"
#include "ship/ship.hpp"
#include "ship/ship_class.hpp"

station_scene::station_scene(lighting_system& lights)
    : game_scene(lights)
    , fleet_anchor_(
        Vector3Scale(kWarpDirection, -kWarpRouteDistance), "FLEET") {}

void station_scene::build(mesh_renderer& renderer) {
    const scene_rebase star_rebase = scene_rebase::between(
        Vector3Scale(
            kWarpDirection,
            kWarpCorridorDistance - kWarpArrivalDistance),
        Vector3 { 0.0f, 0.0f, 0.0f });
    const Vector3 star_position = star_rebase.apply(kFleetStarPosition);

    auto& main_star = objects_.add<star>(
        star_position, 255, 190, 155, 255);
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
        Vector3Normalize(Vector3Subtract(star_position, planet_position)),
        2600.0f, planet_look);

    objects_.add<station_object>(
        renderer, station_position, kWarpStationYawDeg);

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
