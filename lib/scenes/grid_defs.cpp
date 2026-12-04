#include "scenes/grid_def.hpp"

#include <raymath.h>

#include <cmath>
#include <vector>

#include "scenes/system_layout.hpp"
#include "scenes/warp_path.hpp"
#include "utils/units.hpp"

namespace {

const Vector3 kSunDirection = Vector3Normalize(kFleetStarPosition);

const Vector3 kGatePosition { 0.0f, -55.0f, -1200.0f };
const Vector3 kBlackHoleReturnGate { 0.0f, 0.0f, 1700.0f };
const Vector3 kBlackHoleDirection { 0.35f, -0.12f, -0.93f };

const char* const kPlayerLoadout[] = {
    "pulse_laser_s", "autocannon_s", "shield_restorer_s", "armor_repairer_s"
};

std::vector<const char*> player_loadout() {
    return std::vector<const char*>(
        std::begin(kPlayerLoadout), std::end(kPlayerLoadout));
}

grid_object_spec star_object() {
    grid_object_spec spec;
    spec.kind = grid_object_kind::star;
    spec.position = kFleetStarPosition;
    spec.light_color = Color { 255, 190, 155, 255 };
    spec.intensity = 10.0f;
    spec.scale = 1000.0f;
    return spec;
}

grid_object_spec planet_object(const Vector3& position, float radius,
                               const char* texture) {
    grid_object_spec spec;
    spec.kind = grid_object_kind::planet;
    spec.position = position;
    spec.radius = radius;
    spec.texture = texture;
    spec.sun_direction = kSunDirection;
    spec.atmosphere = Color { 150, 190, 230, 255 };
    spec.sun_color = Color { 255, 190, 155, 255 };
    spec.day_seconds = 600.0f;
    spec.axial_tilt_degrees = 20.0f;
    return spec;
}

grid_anchor_spec site_anchor(scene_id from, scene_id to, const char* label) {
    grid_anchor_spec spec;
    spec.position = site_anchor_position(from, to);
    spec.label = label;
    spec.destination = to;
    return spec;
}

map_marker site_marker(scene_id from, scene_id to, const char* label) {
    return map_marker {
        site_map_position(from, to), label, map_marker_kind::site, 0.0f,
        site_distance_au(from, to)
    };
}

grid_def make_fleet() {
    grid_def def;
    def.id = scene_id::fleet;
    def.site = "FLEET";
    def.spawn = { 0.0f, 0.0f, 0.0f };
    def.spawn_yaw_deg = 0.0f;
    def.player_weapons = player_loadout();

    const Vector3 planet_position { 10400.0f, -2500.0f, -6000.0f };
    def.objects.push_back(star_object());
    def.objects.push_back(planet_object(
        planet_position, 3200.0f, "assets/planets/kepler.png"));

    def.anchors.push_back(site_anchor(scene_id::fleet, scene_id::station, "STATION"));
    def.anchors.push_back(site_anchor(scene_id::fleet, scene_id::gate, "GATE"));
    def.anchors.push_back(site_anchor(scene_id::fleet, scene_id::belt, "BELT"));

    def.markers.push_back(map_marker {
        kFleetStarPosition, "STAR", map_marker_kind::star, 0.0f });
    def.markers.push_back(map_marker {
        planet_position, "PLANET", map_marker_kind::planet, 0.0f });
    def.markers.push_back(site_marker(scene_id::fleet, scene_id::station, "STATION"));
    def.markers.push_back(site_marker(scene_id::fleet, scene_id::gate, "GATE"));
    def.markers.push_back(site_marker(scene_id::fleet, scene_id::belt, "BELT"));

    grid_enemy_spec escort;
    escort.ship_class = "corvette_glb";
    escort.position = { -46.0f, -4.5f, -40.0f };
    escort.yaw_deg = -60.0f;
    escort.aim_at_player = true;
    for (int i = 0; i < 5; i++) {
        escort.weapons.push_back("pulse_laser_s");
    }
    escort.weapons.push_back("point_defence_s");
    escort.weapons.push_back("point_defence_s");
    def.enemies.push_back(escort);

    grid_enemy_spec titan;
    titan.ship_class = "titan_blockout";
    titan.position = { 110.0f, 40.0f, -1500.0f };
    titan.yaw_deg = 105.0f;
    titan.weapons = {
        "spinal_lance_c", "beam_lance_c", "beam_lance_c", "flak_battery_c",
        "flak_battery_c", "point_defence_c", "point_defence_c",
        "point_defence_c", "point_defence_c"
    };
    def.enemies.push_back(titan);

    const Vector3 incoming_end { 40.0f, -8.0f, -120.0f };
    grid_enemy_spec incoming;
    incoming.ship_class = "corvette_glb";
    incoming.warp_in = true;
    incoming.warp_in_end = incoming_end;
    incoming.warp_in_start = Vector3Add(
        incoming_end, Vector3Scale(Vector3Normalize(incoming_end), 8000.0f));
    incoming.warp_in_yaw_deg = atan2f(incoming_end.x, incoming_end.z) * RAD2DEG;
    def.enemies.push_back(incoming);

    def.aim_at_first_enemy = true;
    return def;
}

grid_def make_station() {
    grid_def def;
    def.id = scene_id::station;
    def.site = "STATION";
    def.spawn = { 0.0f, 0.0f, 0.0f };
    def.spawn_yaw_deg = atan2f(-kWarpDirection.x, -kWarpDirection.z) * RAD2DEG;
    def.player_weapons = player_loadout();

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

    def.objects.push_back(star_object());
    def.objects.push_back(planet_object(
        planet_position, 2600.0f, "assets/planets/gas_giant.png"));

    grid_object_spec station;
    station.kind = grid_object_kind::station;
    station.position = station_position;
    station.yaw_deg = kWarpStationYawDeg;
    def.objects.push_back(station);

    def.anchors.push_back(site_anchor(scene_id::station, scene_id::fleet, "FLEET"));
    def.anchors.push_back(site_anchor(scene_id::station, scene_id::gate, "GATE"));
    def.anchors.push_back(site_anchor(scene_id::station, scene_id::belt, "BELT"));

    def.markers.push_back(map_marker {
        kFleetStarPosition, "STAR", map_marker_kind::star, 0.0f });
    def.markers.push_back(map_marker {
        planet_position, "PLANET", map_marker_kind::planet, 0.0f });
    def.markers.push_back(map_marker {
        station_position, "STATION", map_marker_kind::station, 0.0f });
    def.markers.push_back(site_marker(scene_id::station, scene_id::fleet, "FLEET"));
    def.markers.push_back(site_marker(scene_id::station, scene_id::gate, "GATE"));
    def.markers.push_back(site_marker(scene_id::station, scene_id::belt, "BELT"));
    return def;
}

grid_def make_gate() {
    grid_def def;
    def.id = scene_id::gate;
    def.site = "GATE";
    def.spawn = { 0.0f, 0.0f, 0.0f };
    def.spawn_yaw_deg = 0.0f;
    def.player_weapons = player_loadout();

    def.objects.push_back(star_object());

    grid_object_spec gate;
    gate.kind = grid_object_kind::gate;
    gate.position = kGatePosition;
    gate.yaw_deg = 0.0f;
    def.objects.push_back(gate);

    def.anchors.push_back(site_anchor(scene_id::gate, scene_id::fleet, "FLEET"));
    def.anchors.push_back(site_anchor(scene_id::gate, scene_id::station, "STATION"));
    def.anchors.push_back(site_anchor(scene_id::gate, scene_id::belt, "BELT"));

    grid_anchor_spec cygnus;
    cygnus.position = Vector3Scale(
        Vector3Normalize(kGatePosition), kWarpSystemDistance);
    cygnus.label = "CYGNUS";
    cygnus.destination = scene_id::blackhole;
    def.anchors.push_back(cygnus);

    def.markers.push_back(map_marker {
        kFleetStarPosition, "STAR", map_marker_kind::star, 0.0f });
    def.markers.push_back(map_marker {
        kGatePosition, "STARGATE", map_marker_kind::gate, 0.0f });
    def.markers.push_back(site_marker(scene_id::gate, scene_id::fleet, "FLEET"));
    def.markers.push_back(site_marker(scene_id::gate, scene_id::station, "STATION"));
    def.markers.push_back(site_marker(scene_id::gate, scene_id::belt, "BELT"));
    return def;
}

grid_def make_belt() {
    grid_def def;
    def.id = scene_id::belt;
    def.site = "BELT";
    def.spawn = { 0.0f, 0.0f, 0.0f };
    def.spawn_yaw_deg = 0.0f;
    def.player_weapons = player_loadout();

    def.objects.push_back(star_object());

    grid_object_spec field;
    field.kind = grid_object_kind::asteroid_field;
    field.seed = 0x5eed1234u;
    def.objects.push_back(field);

    def.anchors.push_back(site_anchor(scene_id::belt, scene_id::fleet, "FLEET"));
    def.anchors.push_back(site_anchor(scene_id::belt, scene_id::station, "STATION"));
    def.anchors.push_back(site_anchor(scene_id::belt, scene_id::gate, "GATE"));

    def.markers.push_back(map_marker {
        kFleetStarPosition, "STAR", map_marker_kind::star, 0.0f });
    def.markers.push_back(site_marker(scene_id::belt, scene_id::fleet, "FLEET"));
    def.markers.push_back(site_marker(scene_id::belt, scene_id::station, "STATION"));
    def.markers.push_back(site_marker(scene_id::belt, scene_id::gate, "GATE"));
    return def;
}

grid_def make_blackhole() {
    grid_def def;
    def.id = scene_id::blackhole;
    def.system = "CYGNUS";
    def.site = "GATE";
    def.spawn = { 0.0f, 0.0f, 0.0f };
    def.spawn_yaw_deg = 0.0f;
    def.player_weapons = player_loadout();

    grid_object_spec hole;
    hole.kind = grid_object_kind::black_hole;
    hole.position = kBlackHoleDirection;
    def.objects.push_back(hole);

    grid_object_spec gate;
    gate.kind = grid_object_kind::gate;
    gate.position = kBlackHoleReturnGate;
    gate.yaw_deg = 180.0f;
    def.objects.push_back(gate);

    grid_anchor_spec kepler;
    kepler.position = Vector3Scale(
        Vector3Normalize(kBlackHoleReturnGate), kWarpSystemDistance);
    kepler.label = "KEPLER";
    kepler.destination = scene_id::gate;
    def.anchors.push_back(kepler);

    def.markers.push_back(map_marker {
        Vector3 { 0.0f, 0.0f, -3000.0f },
        "BLACK HOLE", map_marker_kind::star, 0.0f });
    def.markers.push_back(map_marker {
        kBlackHoleReturnGate, "STARGATE", map_marker_kind::gate, 0.0f });
    def.markers.push_back(map_marker {
        Vector3 { 0.0f, 0.0f, 20000.0f },
        "KEPLER", map_marker_kind::site, 0.0f,
        kWarpSystemDistanceLy * static_cast<float>(kAuPerLy) });
    return def;
}

const std::vector<grid_def>& defs() {
    static const std::vector<grid_def> table {
        make_fleet(),
        make_station(),
        make_gate(),
        make_belt(),
        make_blackhole()
    };
    return table;
}

}

const grid_def& grid_def_for(scene_id id) {
    for (const grid_def& def : defs()) {
        if (def.id == id) {
            return def;
        }
    }
    return defs().front();
}
