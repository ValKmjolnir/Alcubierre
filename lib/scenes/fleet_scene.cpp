#include "scenes/fleet_scene.hpp"

#include <raymath.h>

#include "object/planet.hpp"
#include "object/star.hpp"
#include "rendering/mesh_renderer.hpp"
#include "scenes/system_layout.hpp"
#include "scenes/warp_path.hpp"
#include "ship/ship.hpp"
#include "ship/ship_class.hpp"
#include "ship/warp_in_ship.hpp"

fleet_scene::fleet_scene(lighting_system& lights)
    : game_scene(lights) {
    add_anchor(
        site_anchor_position(scene_id::fleet, scene_id::station),
        "STATION", scene_id::station);
    add_anchor(
        site_anchor_position(scene_id::fleet, scene_id::gate),
        "GATE", scene_id::gate);
    add_anchor(
        site_anchor_position(scene_id::fleet, scene_id::belt),
        "BELT", scene_id::belt);
}

void fleet_scene::build(mesh_renderer& renderer) {
    const Vector3 player_pos { 0.0f, 0.0f, 0.0f };
    const Vector3 escort_pos { -46.0f, -4.5f, -40.0f };
    const float escort_yaw = -60.0f;
    const Vector3 titan_pos { 110.0f, 40.0f, -1500.0f };
    const float titan_yaw = 105.0f;

    auto& main_star = objects_.add<star>(
        kFleetStarPosition, 255, 190, 155, 255);
    main_star.set_intensity(10.0f);
    main_star.set_scale(1000.0f);

    planet_style planet_look;
    planet_look.texture = "assets/planets/kepler.png";
    planet_look.albedo = WHITE;
    planet_look.atmosphere = Color { 150, 190, 230, 255 };
    planet_look.sun_color = Color { 255, 190, 155, 255 };
    planet_look.day_seconds = 600.0f;
    planet_look.axial_tilt_degrees = 20.0f;

    const Vector3 planet_position { 10400.0f, -2500.0f, -6000.0f };
    objects_.add<planet>(
        planet_position,
        Vector3Normalize(kFleetStarPosition), 3200.0f, planet_look);

    map_static_.push_back(map_marker {
        kFleetStarPosition, "STAR", map_marker_kind::star, 0.0f });
    map_static_.push_back(map_marker {
        planet_position, "PLANET", map_marker_kind::planet, 0.0f });
    map_static_.push_back(map_marker {
        Vector3Scale(kWarpDirection, kWarpCorridorDistance),
        "STATION", map_marker_kind::site, 0.0f });
    map_static_.push_back(map_marker {
        site_map_position(scene_id::fleet, scene_id::gate),
        "GATE", map_marker_kind::site, 0.0f });
    map_static_.push_back(map_marker {
        site_map_position(scene_id::fleet, scene_id::belt),
        "BELT", map_marker_kind::site, 0.0f });

    const auto ship_class_of = [](const char* id) -> const ship_class_def& {
        const ship_class_def* def = find_ship_class(id);
        if (!def) {
            TraceLog(LOG_FATAL, "unknown ship class %s", id);
        }
        return *def;
    };
    const auto weapon_of = [](const char* id) -> const weapon_def& {
        const weapon_def* def = find_weapon(id);
        if (!def) {
            TraceLog(LOG_FATAL, "unknown weapon %s", id);
        }
        return *def;
    };

    auto& player = objects_.add<ship>(
        renderer, ship_class_of("corvette_glb"), player_pos, 0.0f);
    player_ = &player;

    auto& escort = objects_.add<ship>(
        renderer, ship_class_of("corvette_glb"), escort_pos, escort_yaw);
    auto& titan = objects_.add<ship>(
        renderer, ship_class_of("titan_blockout"), titan_pos, titan_yaw);
    hostiles_.push_back(&escort);
    hostiles_.push_back(&titan);

    const Vector3 incoming_end { 40.0f, -8.0f, -120.0f };
    const Vector3 incoming_start = Vector3Add(
        incoming_end, Vector3Scale(Vector3Normalize(incoming_end), 8000.0f));
    const float incoming_yaw = atan2f(incoming_end.x, incoming_end.z) * RAD2DEG;
    auto& incoming = objects_.add<warp_in_ship>(
        renderer, ship_class_of("corvette_glb"),
        incoming_start, incoming_end, incoming_yaw);
    hostiles_.push_back(&incoming);

    player.install_weapon(0, weapon_of("pulse_laser_s"));
    player.install_weapon(1, weapon_of("autocannon_s"));
    player.install_weapon(2, weapon_of("shield_restorer_s"));
    player.install_weapon(3, weapon_of("armor_repairer_s"));

    for (int i = 0; i < 5; i++) {
        escort.install_weapon(i, weapon_of("pulse_laser_s"));
    }
    escort.install_weapon(5, weapon_of("point_defence_s"));
    escort.install_weapon(6, weapon_of("point_defence_s"));

    titan.install_weapon(0, weapon_of("spinal_lance_c"));
    titan.install_weapon(1, weapon_of("beam_lance_c"));
    titan.install_weapon(2, weapon_of("beam_lance_c"));
    titan.install_weapon(3, weapon_of("flak_battery_c"));
    titan.install_weapon(4, weapon_of("flak_battery_c"));
    for (int i = 5; i < 9; i++) {
        titan.install_weapon(i, weapon_of("point_defence_c"));
    }

    player.aim_at(escort);
    escort.aim_at(player);
}
