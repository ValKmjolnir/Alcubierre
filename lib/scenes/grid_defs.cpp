#include "scenes/grid_def.hpp"

#include <raymath.h>

#include <cmath>
#include <vector>

#include "scenes/system_layout.hpp"
#include "scenes/warp_path.hpp"
#include "utils/units.hpp"

namespace {

const Vector3 kGatePosition { 0.0f, -55.0f, -1200.0f };
const Vector3 kBlackHoleReturnGate { 0.0f, 0.0f, 1700.0f };
constexpr const char* kStationModel = "assets/models/station.glb";
constexpr float kStationModelLength = 1956.0f;

const char* const kPlayerLoadout[] = {
    "pulse_laser_s", "autocannon_s", "shield_restorer_s", "armor_repairer_s"
};

std::vector<const char*> player_loadout() {
    return std::vector<const char*>(
        std::begin(kPlayerLoadout), std::end(kPlayerLoadout));
}

grid_object_spec star_object(scene_id site) {
    grid_object_spec spec;
    spec.kind = grid_object_kind::star;
    spec.position = site_star_position(site);
    spec.light_color = Color { 255, 190, 155, 255 };
    spec.intensity = 10.0f;
    spec.scale = 1000.0f;
    return spec;
}

map_marker star_marker(scene_id site) {
    return map_marker {
        site_star_position(site), "STAR", map_marker_kind::star, 0.0f };
}

grid_object_spec planet_object(scene_id site, const Vector3& position,
                               float radius, const char* texture) {
    grid_object_spec spec;
    spec.kind = grid_object_kind::planet;
    spec.position = position;
    spec.radius = radius;
    spec.texture = texture;
    spec.sun_direction = site_star_direction(site);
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
        site_distance_au(from, to), to
    };
}

grid_object_spec black_hole_object(scene_id site) {
    grid_object_spec spec;
    spec.kind = grid_object_kind::black_hole;
    spec.position = site_black_hole_direction(site);
    return spec;
}

map_marker black_hole_marker(scene_id site) {
    return map_marker {
        site_black_hole_position(site), "BLACK HOLE",
        map_marker_kind::star, 0.0f
    };
}

// Spawn heading that keeps the disk a little to the right of the crosshair,
// the same framing the entry gate uses.
float hole_facing_yaw(scene_id site) {
    const Vector3 direction = site_black_hole_direction(site);
    return atan2f(-direction.x, -direction.z) * RAD2DEG + 21.0f;
}

void link_cygnus_sites(grid_def& def) {
    const scene_id sites[] = {
        scene_id::cygnus_gate,
        scene_id::cygnus_relay,
        scene_id::cygnus_shoal,
        scene_id::cygnus_periapsis,
        scene_id::cygnus_picket,
    };
    for (scene_id site : sites) {
        if (site == def.id) {
            continue;
        }
        def.anchors.push_back(site_anchor(def.id, site, site_label(site)));
        def.markers.push_back(site_marker(def.id, site, site_label(site)));
    }
}

void link_kepler_anchors(grid_def& def) {
    const scene_id sites[] = {
        scene_id::fleet,
        scene_id::station,
        scene_id::gate,
        scene_id::belt,
    };
    for (scene_id site : sites) {
        if (site == def.id) {
            continue;
        }
        def.anchors.push_back(site_anchor(def.id, site, site_label(site)));
    }
}

void link_cygnus_anchors(grid_def& def) {
    const scene_id sites[] = {
        scene_id::cygnus_gate,
        scene_id::cygnus_relay,
        scene_id::cygnus_shoal,
        scene_id::cygnus_periapsis,
        scene_id::cygnus_picket,
    };
    for (scene_id site : sites) {
        if (site == def.id) {
            continue;
        }
        def.anchors.push_back(site_anchor(def.id, site, site_label(site)));
    }
}

Vector3 heading(float yaw_deg) {
    return Vector3Transform(
        Vector3 { 0.0f, 0.0f, -1.0f }, MatrixRotateY(yaw_deg * DEG2RAD));
}

grid_def make_fleet() {
    grid_def def;
    def.id = scene_id::fleet;
    def.site = "FLEET";
    def.spawn = { 0.0f, 0.0f, 0.0f };
    def.spawn_yaw_deg = 0.0f;
    def.player_weapons = player_loadout();

    const Vector3 planet_position { 30160.0f, -7250.0f, -17400.0f };
    def.objects.push_back(star_object(def.id));
    def.objects.push_back(planet_object(
        def.id, planet_position, 20880.0f, "assets/planets/kepler.png"));

    def.anchors.push_back(site_anchor(scene_id::fleet, scene_id::station, "STATION"));
    def.anchors.push_back(site_anchor(scene_id::fleet, scene_id::gate, "GATE"));
    def.anchors.push_back(site_anchor(scene_id::fleet, scene_id::belt, "BELT"));

    def.markers.push_back(star_marker(def.id));
    def.markers.push_back(map_marker {
        planet_position, "PLANET", map_marker_kind::planet, 0.0f });
    def.markers.push_back(site_marker(scene_id::fleet, scene_id::station, "STATION"));
    def.markers.push_back(site_marker(scene_id::fleet, scene_id::gate, "GATE"));
    def.markers.push_back(site_marker(scene_id::fleet, scene_id::belt, "BELT"));

    grid_ship_spec escort;
    escort.ship_class = "corvette_glb";
    escort.position = { -46.0f, -4.5f, -40.0f };
    escort.yaw_deg = -60.0f;
    escort.aim_at_player = true;
    escort.faction = faction_id::marauders;
    for (int i = 0; i < 5; i++) {
        escort.weapons.push_back("pulse_laser_s");
    }
    escort.weapons.push_back("point_defence_s");
    escort.weapons.push_back("point_defence_s");
    def.ships.push_back(escort);

    grid_ship_spec titan;
    titan.ship_class = "titan_blockout";
    titan.position = { 110.0f, 40.0f, -1500.0f };
    titan.yaw_deg = 105.0f;
    titan.faction = faction_id::marauders;
    titan.ai_behavior = ship_ai_behavior::keep_range;
    titan.weapons = {
        "spinal_lance_c", "beam_lance_c", "beam_lance_c", "flak_battery_c",
        "flak_battery_c", "point_defence_c", "point_defence_c",
        "point_defence_c", "point_defence_c"
    };
    def.ships.push_back(titan);

    const Vector3 incoming_end { 40.0f, -8.0f, -120.0f };
    grid_ship_spec incoming;
    incoming.ship_class = "corvette_glb";
    incoming.warp_in = true;
    incoming.warp_in_end = incoming_end;
    incoming.warp_in_start = Vector3Add(
        incoming_end, Vector3Scale(Vector3Normalize(incoming_end), 8000.0f));
    incoming.warp_in_yaw_deg = atan2f(incoming_end.x, incoming_end.z) * RAD2DEG;
    incoming.faction = faction_id::marauders;
    incoming.auto_engage = true;
    def.ships.push_back(incoming);

    struct duel_spec {
        const char* tag;
        Vector3 position;
        float yaw;
        ship_relation relation;
        std::vector<const char*> weapons;
    };
    const duel_spec duels[] = {
        { "ally_a",  { -230.0f, 14.0f, -290.0f }, -75.0f, ship_relation::friendly,
          { "pulse_laser_s", "pulse_laser_s", "pulse_laser_s", "autocannon_s" } },
        { "ally_b",  { -160.0f, -14.0f, -360.0f }, -105.0f, ship_relation::friendly,
          { "pulse_laser_s", "pulse_laser_s", "autocannon_s" } },
        { "ally_c",  { -110.0f, 18.0f, -300.0f }, -85.0f, ship_relation::friendly,
          { "pulse_laser_s", "pulse_laser_s", "autocannon_s", "autocannon_s" } },
        { "ally_d",  { -210.0f, -8.0f, -390.0f }, -95.0f, ship_relation::friendly,
          { "pulse_laser_s", "pulse_laser_s", "autocannon_s" } },
        { "ally_e",  { -120.0f, -16.0f, -350.0f }, -70.0f, ship_relation::friendly,
          { "pulse_laser_s", "autocannon_s", "autocannon_s" } },
        { "raider_a", { 100.0f, -12.0f, -370.0f }, 100.0f, ship_relation::hostile,
          { "pulse_laser_s", "pulse_laser_s", "pulse_laser_s", "autocannon_s" } },
        { "raider_b", { 170.0f, 16.0f, -330.0f }, 85.0f, ship_relation::hostile,
          { "pulse_laser_s", "pulse_laser_s", "autocannon_s" } },
        { "raider_c", { 220.0f, -8.0f, -410.0f }, 105.0f, ship_relation::hostile,
          { "pulse_laser_s", "pulse_laser_s", "autocannon_s", "autocannon_s" } },
        { "raider_d", { 130.0f, 10.0f, -450.0f }, 75.0f, ship_relation::hostile,
          { "autocannon_s", "autocannon_s", "autocannon_s", "pulse_laser_s" } },
        { "raider_e", { 200.0f, -18.0f, -350.0f }, 95.0f, ship_relation::hostile,
          { "pulse_laser_s", "pulse_laser_s", "pulse_laser_s", "pulse_laser_s",
            "autocannon_s" } },
    };
    for (const duel_spec& duel : duels) {
        grid_ship_spec unit;
        unit.ship_class = "corvette_glb";
        unit.position = duel.position;
        unit.yaw_deg = duel.yaw;
        unit.relation = duel.relation;
        unit.faction = duel.relation == ship_relation::friendly
            ? faction_id::verge : faction_id::marauders;
        unit.auto_engage = true;
        unit.weapons = duel.weapons;
        def.ships.push_back(unit);
    }

    struct display_spec {
        const char* ship_class;
        Vector3 position;
        float yaw;
    };
    const display_spec display_fleet[] = {
        { "destroyer",    { -150.0f, 0.0f, -140.0f }, 78.0f },
        { "cruiser",      { -240.0f, 0.0f, -215.0f }, 82.0f },
        { "battlecruiser", { -360.0f, 0.0f, -330.0f }, 85.0f },
        { "battleship",   { -480.0f, 0.0f, -470.0f }, 88.0f },
        { "carrier",      { -560.0f, 0.0f, -720.0f }, 92.0f },
        { "dreadnought",  { -660.0f, 0.0f, -1050.0f }, 92.0f },
        { "supercarrier", { -780.0f, 0.0f, -1480.0f }, 92.0f },
    };
    for (const display_spec& row : display_fleet) {
        grid_ship_spec unit;
        unit.ship_class = row.ship_class;
        unit.position = row.position;
        unit.yaw_deg = row.yaw;
        unit.relation = ship_relation::neutral;
        def.ships.push_back(unit);
    }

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
    const Vector3 planet_position = Vector3Add(
        Vector3Add(Vector3Scale(kWarpDirection, 28000.0f),
                   Vector3Scale(station_side, 22000.0f)),
        Vector3 { 0.0f, -11000.0f, 0.0f });

    def.objects.push_back(star_object(def.id));
    def.objects.push_back(planet_object(
        def.id, planet_position, 21800.0f, "assets/planets/gas_giant.png"));

    grid_object_spec station;
    station.kind = grid_object_kind::station;
    station.position = station_position;
    station.yaw_deg = kWarpStationYawDeg;
    station.model = kStationModel;
    station.model_length = kStationModelLength;
    def.objects.push_back(station);

    def.anchors.push_back(site_anchor(scene_id::station, scene_id::fleet, "FLEET"));
    def.anchors.push_back(site_anchor(scene_id::station, scene_id::gate, "GATE"));
    def.anchors.push_back(site_anchor(scene_id::station, scene_id::belt, "BELT"));

    def.markers.push_back(star_marker(def.id));
    def.markers.push_back(map_marker {
        planet_position, "PLANET", map_marker_kind::planet, 0.0f });
    def.markers.push_back(map_marker {
        station_position, "STATION", map_marker_kind::station, 0.0f });
    def.markers.push_back(site_marker(scene_id::station, scene_id::fleet, "FLEET"));
    def.markers.push_back(site_marker(scene_id::station, scene_id::gate, "GATE"));
    def.markers.push_back(site_marker(scene_id::station, scene_id::belt, "BELT"));

    const Vector3 patrol_positions[] = {
        { -85.0f, 6.0f, -110.0f },
        { 70.0f, -5.0f, -150.0f },
    };
    for (const Vector3& patrol_position : patrol_positions) {
        grid_ship_spec patrol;
        patrol.ship_class = "corvette_glb";
        patrol.position = patrol_position;
        patrol.yaw_deg = atan2f(patrol_position.x, patrol_position.z) * RAD2DEG;
        patrol.relation = ship_relation::friendly;
        patrol.faction = faction_id::verge;
        patrol.auto_engage = true;
        patrol.weapons = { "pulse_laser_s", "pulse_laser_s", "autocannon_s" };
        def.ships.push_back(patrol);
    }
    return def;
}

grid_def make_gate() {
    grid_def def;
    def.id = scene_id::gate;
    def.site = "GATE";
    def.spawn = { 0.0f, 0.0f, 0.0f };
    def.spawn_yaw_deg = 0.0f;
    def.player_weapons = player_loadout();

    def.objects.push_back(star_object(def.id));

    const Vector3 planet_position { -17796.0f, -9866.0f, -29606.0f };
    def.objects.push_back(planet_object(
        def.id, planet_position, 20800.0f, "assets/planets/desert.png"));

    grid_object_spec gate;
    gate.kind = grid_object_kind::gate;
    gate.position = kGatePosition;
    gate.yaw_deg = 0.0f;
    gate.model = "assets/models/gate.glb";
    gate.model_length = 452.0f;
    def.objects.push_back(gate);

    def.anchors.push_back(site_anchor(scene_id::gate, scene_id::fleet, "FLEET"));
    def.anchors.push_back(site_anchor(scene_id::gate, scene_id::station, "STATION"));
    def.anchors.push_back(site_anchor(scene_id::gate, scene_id::belt, "BELT"));

    grid_anchor_spec cygnus;
    cygnus.position = kGatePosition;
    cygnus.label = "CYGNUS";
    cygnus.destination = scene_id::cygnus_gate;
    cygnus.display_distance_ly = kWarpSystemDistanceLy;
    def.anchors.push_back(cygnus);

    def.markers.push_back(star_marker(def.id));
    def.markers.push_back(map_marker {
        planet_position, "PLANET", map_marker_kind::planet, 0.0f });
    map_marker gate_marker {
        kGatePosition, "STARGATE - CYGNUS", map_marker_kind::gate, 0.0f
    };
    gate_marker.destination = scene_id::cygnus_gate;
    gate_marker.warpable = true;
    def.markers.push_back(gate_marker);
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

    def.objects.push_back(star_object(def.id));

    grid_object_spec field;
    field.kind = grid_object_kind::asteroid_field;
    field.seed = 0x5eed1234u;
    def.objects.push_back(field);

    def.anchors.push_back(site_anchor(scene_id::belt, scene_id::fleet, "FLEET"));
    def.anchors.push_back(site_anchor(scene_id::belt, scene_id::station, "STATION"));
    def.anchors.push_back(site_anchor(scene_id::belt, scene_id::gate, "GATE"));

    def.markers.push_back(star_marker(def.id));
    def.markers.push_back(site_marker(scene_id::belt, scene_id::fleet, "FLEET"));
    def.markers.push_back(site_marker(scene_id::belt, scene_id::station, "STATION"));
    def.markers.push_back(site_marker(scene_id::belt, scene_id::gate, "GATE"));
    return def;
}

grid_def make_cygnus_gate() {
    grid_def def;
    def.id = scene_id::cygnus_gate;
    def.system = "CYGNUS";
    def.site = "GATE";
    def.spawn = { 0.0f, 0.0f, 0.0f };
    def.spawn_yaw_deg = 0.0f;
    def.player_weapons = player_loadout();

    def.objects.push_back(black_hole_object(def.id));

    grid_object_spec gate;
    gate.kind = grid_object_kind::gate;
    gate.position = kBlackHoleReturnGate;
    gate.yaw_deg = 180.0f;
    gate.model = "assets/models/gate.glb";
    gate.model_length = 452.0f;
    def.objects.push_back(gate);

    grid_anchor_spec kepler;
    kepler.position = Vector3 {
        kBlackHoleReturnGate.x, 0.0f, kBlackHoleReturnGate.z
    };
    kepler.label = "KEPLER";
    kepler.destination = scene_id::gate;
    kepler.display_distance_ly = kWarpSystemDistanceLy;
    def.anchors.push_back(kepler);

    link_cygnus_sites(def);

    def.markers.push_back(black_hole_marker(def.id));
    map_marker gate_marker {
        kBlackHoleReturnGate, "STARGATE - KEPLER", map_marker_kind::gate, 0.0f
    };
    gate_marker.destination = scene_id::gate;
    gate_marker.warpable = true;
    def.markers.push_back(gate_marker);
    return def;
}

grid_def make_cygnus_relay() {
    grid_def def;
    def.id = scene_id::cygnus_relay;
    def.system = "CYGNUS";
    def.site = "RELAY";
    def.spawn = { 0.0f, 0.0f, 0.0f };
    def.spawn_yaw_deg = hole_facing_yaw(def.id);
    def.player_weapons = player_loadout();

    def.objects.push_back(black_hole_object(def.id));

    // Ahead and slightly left of the spawn heading so the station frames
    // against the disk; placed back for the full-size station model.
    const Vector3 forward = heading(def.spawn_yaw_deg);
    const Vector3 right { -forward.z, 0.0f, forward.x };
    const Vector3 station_position = Vector3Add(
        Vector3Add(Vector3Scale(forward, 1400.0f), Vector3Scale(right, -380.0f)),
        Vector3 { 0.0f, 90.0f, 0.0f });

    grid_object_spec station;
    station.kind = grid_object_kind::station;
    station.position = station_position;
    station.yaw_deg = 35.0f;
    station.model = kStationModel;
    station.model_length = kStationModelLength;
    def.objects.push_back(station);

    const Vector3 planet_position = Vector3Add(
        Vector3Add(Vector3Scale(forward, 20000.0f),
                   Vector3Scale(right, -21600.0f)),
        Vector3 { 0.0f, -8000.0f, 0.0f });
    grid_object_spec planet = planet_object(
        def.id, planet_position, 11700.0f, "assets/planets/saturn.png");
    planet.atmosphere = Color { 208, 190, 162, 255 };
    planet.sun_color = Color { 255, 224, 190, 255 };
    planet.axial_tilt_degrees = 26.7f;
    planet.ring_inner_radius = 1.24f;
    planet.ring_outer_radius = 2.32f;
    planet.ring_color = Color { 228, 210, 174, 255 };
    planet.sun_direction = Vector3Normalize(
        Vector3 { -0.30f, 0.60f, -0.74f });
    def.objects.push_back(planet);

    link_cygnus_sites(def);

    def.markers.push_back(black_hole_marker(def.id));
    def.markers.push_back(map_marker {
        planet_position, "PLANET", map_marker_kind::planet, 0.0f });
    def.markers.push_back(map_marker {
        station_position, "RELAY", map_marker_kind::station, 0.0f });
    return def;
}

grid_def make_cygnus_shoal() {
    grid_def def;
    def.id = scene_id::cygnus_shoal;
    def.system = "CYGNUS";
    def.site = "SHOAL";
    def.spawn = { 0.0f, 0.0f, 0.0f };
    def.spawn_yaw_deg = hole_facing_yaw(def.id);
    def.player_weapons = player_loadout();

    def.objects.push_back(black_hole_object(def.id));

    grid_object_spec field;
    field.kind = grid_object_kind::asteroid_field;
    field.seed = 0x0c9a5eedu;
    def.objects.push_back(field);

    link_cygnus_sites(def);

    def.markers.push_back(black_hole_marker(def.id));
    return def;
}

grid_def make_cygnus_periapsis() {
    grid_def def;
    def.id = scene_id::cygnus_periapsis;
    def.system = "CYGNUS";
    def.site = "PERIAPSIS";
    def.spawn = { 0.0f, 0.0f, 0.0f };
    def.spawn_yaw_deg = hole_facing_yaw(def.id);
    def.player_weapons = player_loadout();

    def.objects.push_back(black_hole_object(def.id));

    link_cygnus_sites(def);

    def.markers.push_back(black_hole_marker(def.id));
    return def;
}

grid_def make_cygnus_picket() {
    grid_def def;
    def.id = scene_id::cygnus_picket;
    def.system = "CYGNUS";
    def.site = "PICKET";
    def.spawn = { 0.0f, 0.0f, 0.0f };
    def.spawn_yaw_deg = hole_facing_yaw(def.id);
    def.player_weapons = player_loadout();

    def.objects.push_back(black_hole_object(def.id));

    const Vector3 forward = heading(def.spawn_yaw_deg);
    const Vector3 right { -forward.z, 0.0f, forward.x };
    const Vector3 patrol_position = Vector3Add(
        Vector3Add(Vector3Scale(forward, 150.0f), Vector3Scale(right, 55.0f)),
        Vector3 { 0.0f, 8.0f, 0.0f });

    grid_ship_spec picket;
    picket.ship_class = "corvette_glb";
    picket.position = patrol_position;
    picket.yaw_deg = atan2f(patrol_position.x, patrol_position.z) * RAD2DEG;
    picket.aim_at_player = true;
    picket.faction = faction_id::marauders;
    for (int i = 0; i < 5; i++) {
        picket.weapons.push_back("pulse_laser_s");
    }
    picket.weapons.push_back("point_defence_s");
    picket.weapons.push_back("point_defence_s");
    picket.respawn_seconds = 60.0f;
    def.ships.push_back(picket);

    link_cygnus_sites(def);

    def.markers.push_back(black_hole_marker(def.id));
    return def;
}

grid_object_spec container_object(const Vector3& position, unsigned int seed,
                                  bool data, float yaw_deg = 0.0f) {
    grid_object_spec spec;
    spec.kind = grid_object_kind::container;
    spec.position = position;
    spec.yaw_deg = yaw_deg;
    spec.model = data
        ? "assets/models/kenney_space_kit/craft_cargoB.glb"
        : "assets/models/kenney_space_kit/craft_cargoA.glb";
    spec.model_length = 18.0f;
    spec.container_seed = seed;
    spec.data_container = data;
    return spec;
}

grid_def make_kepler_relic() {
    grid_def def;
    def.id = scene_id::kepler_relic;
    def.site = "RELIC";
    def.spawn = { 0.0f, 0.0f, 0.0f };
    def.spawn_yaw_deg = 0.0f;
    def.player_weapons = player_loadout();

    def.objects.push_back(star_object(def.id));

    grid_object_spec field;
    field.kind = grid_object_kind::asteroid_field;
    field.seed = 0x0a11ce01u;
    def.objects.push_back(field);

    def.objects.push_back(container_object(
        { 120.0f, 6.0f, -160.0f }, 0x11c0ffeeu, false, 20.0f));
    def.objects.push_back(container_object(
        { -95.0f, -8.0f, -235.0f }, 0x22c0ffeeu, false, -35.0f));
    def.objects.push_back(container_object(
        { 25.0f, 12.0f, -300.0f }, 0x33c0ffeeu, false, 75.0f));

    link_kepler_anchors(def);
    return def;
}

grid_def make_cygnus_data() {
    grid_def def;
    def.id = scene_id::cygnus_data;
    def.system = "CYGNUS";
    def.site = "DATA";
    def.spawn = { 0.0f, 0.0f, 0.0f };
    def.spawn_yaw_deg = hole_facing_yaw(def.id);
    def.player_weapons = player_loadout();

    def.objects.push_back(black_hole_object(def.id));

    const Vector3 forward = heading(def.spawn_yaw_deg);
    const Vector3 right { -forward.z, 0.0f, forward.x };
    const struct {
        float ahead;
        float side;
        float up;
        unsigned int seed;
    } caches[] = {
        { 150.0f, -45.0f, 8.0f, 0xd47a0001u },
        { 230.0f, 55.0f, -10.0f, 0xd47a0002u },
        { 300.0f, 0.0f, 4.0f, 0xd47a0003u },
    };
    for (const auto& cache : caches) {
        const Vector3 position = Vector3Add(
            Vector3Add(Vector3Scale(forward, cache.ahead),
                       Vector3Scale(right, cache.side)),
            Vector3 { 0.0f, cache.up, 0.0f });
        def.objects.push_back(container_object(
            position, cache.seed, true, 45.0f));
    }

    link_cygnus_anchors(def);
    return def;
}

grid_def make_kepler_patrol() {
    grid_def def;
    def.id = scene_id::kepler_patrol;
    def.site = "PATROL";
    def.spawn = { 0.0f, 0.0f, 0.0f };
    def.spawn_yaw_deg = 0.0f;
    def.player_weapons = player_loadout();

    def.objects.push_back(star_object(def.id));

    const Vector3 forward = heading(def.spawn_yaw_deg);
    const Vector3 right { -forward.z, 0.0f, forward.x };
    const struct {
        float ahead;
        float side;
        float up;
    } guards[] = {
        { 190.0f, -70.0f, 10.0f },
        { 240.0f, 35.0f, -12.0f },
        { 320.0f, 85.0f, 6.0f },
    };
    for (const auto& guard : guards) {
        grid_ship_spec unit;
        unit.ship_class = "corvette_glb";
        unit.position = Vector3Add(
            Vector3Add(Vector3Scale(forward, guard.ahead),
                       Vector3Scale(right, guard.side)),
            Vector3 { 0.0f, guard.up, 0.0f });
        unit.yaw_deg = atan2f(unit.position.x, unit.position.z) * RAD2DEG;
        unit.relation = ship_relation::hostile;
        unit.faction = faction_id::marauders;
        unit.auto_engage = true;
        unit.weapons = { "pulse_laser_s", "pulse_laser_s", "autocannon_s" };
        def.ships.push_back(unit);
    }

    link_kepler_anchors(def);
    return def;
}

grid_def make_cygnus_cache() {
    grid_def def;
    def.id = scene_id::cygnus_cache;
    def.system = "CYGNUS";
    def.site = "CACHE";
    def.spawn = { 0.0f, 0.0f, 0.0f };
    def.spawn_yaw_deg = hole_facing_yaw(def.id);
    def.player_weapons = player_loadout();

    def.objects.push_back(black_hole_object(def.id));

    const Vector3 forward = heading(def.spawn_yaw_deg);
    const Vector3 right { -forward.z, 0.0f, forward.x };
    const struct {
        float ahead;
        float side;
        float up;
        unsigned int seed;
    } caches[] = {
        { 160.0f, -50.0f, 9.0f, 0xca5e0001u },
        { 240.0f, 50.0f, -8.0f, 0xca5e0002u },
        { 310.0f, 0.0f, 5.0f, 0xca5e0003u },
    };
    for (const auto& cache : caches) {
        const Vector3 position = Vector3Add(
            Vector3Add(Vector3Scale(forward, cache.ahead),
                       Vector3Scale(right, cache.side)),
            Vector3 { 0.0f, cache.up, 0.0f });
        def.objects.push_back(container_object(
            position, cache.seed, true, 45.0f));
    }

    link_cygnus_anchors(def);
    return def;
}

grid_def make_cygnus_combat() {
    grid_def def;
    def.id = scene_id::cygnus_combat;
    def.system = "CYGNUS";
    def.site = "OUTPOST";
    def.spawn = { 0.0f, 0.0f, 0.0f };
    def.spawn_yaw_deg = hole_facing_yaw(def.id);
    def.player_weapons = player_loadout();

    def.objects.push_back(black_hole_object(def.id));

    const Vector3 forward = heading(def.spawn_yaw_deg);
    const Vector3 right { -forward.z, 0.0f, forward.x };
    const struct {
        float ahead;
        float side;
        float up;
    } guards[] = {
        { 190.0f, -70.0f, 10.0f },
        { 240.0f, 35.0f, -12.0f },
        { 320.0f, 85.0f, 6.0f },
    };
    for (const auto& guard : guards) {
        grid_ship_spec unit;
        unit.ship_class = "corvette_glb";
        unit.position = Vector3Add(
            Vector3Add(Vector3Scale(forward, guard.ahead),
                       Vector3Scale(right, guard.side)),
            Vector3 { 0.0f, guard.up, 0.0f });
        unit.yaw_deg = atan2f(unit.position.x, unit.position.z) * RAD2DEG;
        unit.relation = ship_relation::hostile;
        unit.faction = faction_id::marauders;
        unit.auto_engage = true;
        unit.weapons = { "pulse_laser_s", "pulse_laser_s", "autocannon_s" };
        def.ships.push_back(unit);
    }

    link_cygnus_anchors(def);
    return def;
}

const std::vector<grid_def>& defs() {
    static const std::vector<grid_def> table {
        make_fleet(),
        make_station(),
        make_gate(),
        make_belt(),
        make_cygnus_gate(),
        make_cygnus_relay(),
        make_cygnus_shoal(),
        make_cygnus_periapsis(),
        make_cygnus_picket(),
        make_kepler_relic(),
        make_cygnus_data(),
        make_cygnus_combat(),
        make_kepler_patrol(),
        make_cygnus_cache()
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
