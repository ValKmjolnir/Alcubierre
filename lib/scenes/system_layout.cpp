#include "scenes/system_layout.hpp"

#include <raymath.h>

#include <cmath>

#include "scenes/warp_path.hpp"

namespace {

constexpr float kBeltMapDistance = 16000.0f;

// Compressed compass anchor of KEPLER's star. It shares the site scale, so the
// star sits between the fleet and the belt: the belt is on the far side of it.
// A new system adds its own anchor here and returns it from star_anchor().
constexpr Vector3 kKeplerStarPosition { 0.0f, 50.0f, 3000.0f };

// CYGNUS is anchored by its black hole, which sits at the compass origin. The
// entry gate is placed so the hole keeps the direction it was tuned against;
// the rest of the sites sit on a ring around that gate's bearing, so each one
// sees the disk at a different angle.
constexpr Vector3 kCygnusBlackHolePosition { 0.0f, 0.0f, 0.0f };
constexpr float kCygnusGateDistance = 6000.0f;

// One entry per unordered pair. Keep them consistent: every triangle has to
// satisfy a <= b + c, otherwise a site would sit "closer than possible".
struct site_pair {
    scene_id a;
    scene_id b;
    float au;
};

constexpr site_pair kSiteDistances[] = {
    { scene_id::fleet, scene_id::station, 0.42f },
    { scene_id::fleet, scene_id::belt, 3.10f },
    { scene_id::fleet, scene_id::gate, 24.00f },
    { scene_id::station, scene_id::belt, 3.40f },
    { scene_id::station, scene_id::gate, 24.30f },
    { scene_id::belt, scene_id::gate, 27.00f },
    { scene_id::kepler_relic, scene_id::fleet, 6.00f },
    { scene_id::kepler_relic, scene_id::station, 6.30f },
    { scene_id::kepler_relic, scene_id::belt, 4.80f },
    { scene_id::kepler_relic, scene_id::gate, 25.50f },
    { scene_id::kepler_patrol, scene_id::fleet, 7.00f },
    { scene_id::kepler_patrol, scene_id::station, 7.20f },
    { scene_id::kepler_patrol, scene_id::belt, 5.50f },
    { scene_id::kepler_patrol, scene_id::gate, 26.00f },
    { scene_id::kepler_patrol, scene_id::kepler_relic, 8.50f },

    { scene_id::cygnus_gate, scene_id::cygnus_relay, 1.80f },
    { scene_id::cygnus_gate, scene_id::cygnus_shoal, 3.60f },
    { scene_id::cygnus_gate, scene_id::cygnus_periapsis, 0.90f },
    { scene_id::cygnus_gate, scene_id::cygnus_picket, 2.40f },
    { scene_id::cygnus_relay, scene_id::cygnus_shoal, 4.60f },
    { scene_id::cygnus_relay, scene_id::cygnus_periapsis, 1.60f },
    { scene_id::cygnus_relay, scene_id::cygnus_picket, 3.10f },
    { scene_id::cygnus_shoal, scene_id::cygnus_periapsis, 3.20f },
    { scene_id::cygnus_shoal, scene_id::cygnus_picket, 4.40f },
    { scene_id::cygnus_periapsis, scene_id::cygnus_picket, 2.20f },
    { scene_id::cygnus_data, scene_id::cygnus_gate, 2.60f },
    { scene_id::cygnus_data, scene_id::cygnus_relay, 1.80f },
    { scene_id::cygnus_data, scene_id::cygnus_shoal, 2.80f },
    { scene_id::cygnus_data, scene_id::cygnus_periapsis, 2.40f },
    { scene_id::cygnus_data, scene_id::cygnus_picket, 3.50f },
    { scene_id::cygnus_combat, scene_id::cygnus_gate, 1.60f },
    { scene_id::cygnus_combat, scene_id::cygnus_relay, 2.20f },
    { scene_id::cygnus_combat, scene_id::cygnus_shoal, 3.80f },
    { scene_id::cygnus_combat, scene_id::cygnus_periapsis, 1.20f },
    { scene_id::cygnus_combat, scene_id::cygnus_picket, 1.40f },
    { scene_id::cygnus_combat, scene_id::cygnus_data, 2.90f },
    { scene_id::cygnus_cache, scene_id::cygnus_gate, 2.20f },
    { scene_id::cygnus_cache, scene_id::cygnus_relay, 2.00f },
    { scene_id::cygnus_cache, scene_id::cygnus_shoal, 2.80f },
    { scene_id::cygnus_cache, scene_id::cygnus_periapsis, 1.80f },
    { scene_id::cygnus_cache, scene_id::cygnus_picket, 2.60f },
    { scene_id::cygnus_cache, scene_id::cygnus_data, 2.40f },
    { scene_id::cygnus_cache, scene_id::cygnus_combat, 2.00f },
};

// Direction from the CYGNUS entry gate to the black hole. This is the framing
// the hole was tuned against (about 21.7 degrees off the gate's spawn heading).
constexpr Vector3 kCygnusHoleDirection { 0.35f, -0.12f, -0.93f };

Vector3 cygnus_gate_position() {
    return Vector3Scale(
        Vector3Normalize(kCygnusHoleDirection), -kCygnusGateDistance);
}

// Places a CYGNUS site on a ring around the hole, at a bearing measured from
// the entry gate. Radii only shape the compass; real distances are the AU table.
Vector3 cygnus_site(float radius, float bearing_offset_deg) {
    const Vector3 gate = cygnus_gate_position();
    const float bearing = atan2f(gate.x, gate.z) + bearing_offset_deg * DEG2RAD;
    return {
        sinf(bearing) * radius, 0.0f, cosf(bearing) * radius
    };
}

Vector3 map_position(scene_id id) {
    switch (id) {
    case scene_id::fleet:
        return { 0.0f, 0.0f, 0.0f };
    case scene_id::station:
        return Vector3Scale(kWarpDirection, kWarpCorridorDistance);
    case scene_id::gate:
        return Vector3Scale(kGateDirection, kWarpCorridorDistance);
    case scene_id::belt:
        return Vector3Scale(kBeltDirection, kBeltMapDistance);
    case scene_id::cygnus_gate:
        return cygnus_gate_position();
    case scene_id::cygnus_relay:
        return cygnus_site(4200.0f, 110.0f);
    case scene_id::cygnus_shoal:
        return cygnus_site(7000.0f, 205.0f);
    case scene_id::cygnus_periapsis:
        return cygnus_site(1800.0f, 330.0f);
    case scene_id::cygnus_picket:
        return cygnus_site(5200.0f, 250.0f);
    case scene_id::kepler_relic:
        return { -5200.0f, 0.0f, 9800.0f };
    case scene_id::cygnus_data:
        return cygnus_site(6200.0f, 155.0f);
    case scene_id::cygnus_combat:
        return cygnus_site(3400.0f, 280.0f);
    case scene_id::kepler_patrol:
        return { -7000.0f, 0.0f, 6000.0f };
    case scene_id::cygnus_cache:
        return cygnus_site(3600.0f, 60.0f);
    case scene_id::station_interior:
        return { 0.0f, 0.0f, 0.0f };
    }
    return { 0.0f, 0.0f, 0.0f };
}

Vector3 star_anchor(scene_id site) {
    switch (site) {
    case scene_id::fleet:
    case scene_id::station:
    case scene_id::gate:
    case scene_id::belt:
    case scene_id::kepler_relic:
    case scene_id::kepler_patrol:
    case scene_id::station_interior:
        return kKeplerStarPosition;
    case scene_id::cygnus_gate:
    case scene_id::cygnus_relay:
    case scene_id::cygnus_shoal:
    case scene_id::cygnus_periapsis:
    case scene_id::cygnus_picket:
    case scene_id::cygnus_data:
    case scene_id::cygnus_combat:
    case scene_id::cygnus_cache:
        // CYGNUS is anchored by its black hole and has no star.
        return Vector3 { 0.0f, 0.0f, 0.0f };
    }
    return Vector3 { 0.0f, 0.0f, 0.0f };
}

}

Vector3 site_map_coordinate(scene_id id) {
    return map_position(id);
}

float site_distance_au(scene_id from, scene_id to) {
    if (from == to) {
        return 0.0f;
    }
    for (const site_pair& pair : kSiteDistances) {
        if ((pair.a == from && pair.b == to)
            || (pair.a == to && pair.b == from)) {
            return pair.au;
        }
    }
    return 10.0f;
}

Vector3 site_direction(scene_id from, scene_id to) {
    const Vector3 delta = Vector3Subtract(map_position(to), map_position(from));
    if (Vector3Length(delta) < 0.001f) {
        return { 0.0f, 0.0f, 1.0f };
    }
    return Vector3Normalize(delta);
}

Vector3 site_anchor_position(scene_id from, scene_id to) {
    const float units = site_distance_au(from, to) * kWarpUnitsPerAu;
    return Vector3Scale(site_direction(from, to), units);
}

Vector3 site_map_position(scene_id from, scene_id to) {
    return Vector3Scale(site_direction(from, to), kWarpCorridorDistance);
}

Vector3 site_star_position(scene_id site) {
    return Vector3Subtract(star_anchor(site), map_position(site));
}

Vector3 site_star_direction(scene_id site) {
    const Vector3 offset = site_star_position(site);
    if (Vector3Length(offset) < 0.001f) {
        return { 0.0f, 0.0f, 1.0f };
    }
    return Vector3Normalize(offset);
}

Vector3 site_black_hole_position(scene_id site) {
    return Vector3Subtract(kCygnusBlackHolePosition, map_position(site));
}

Vector3 site_black_hole_direction(scene_id site) {
    const Vector3 offset = site_black_hole_position(site);
    if (Vector3Length(offset) < 0.001f) {
        return { 0.0f, 0.0f, 1.0f };
    }
    return Vector3Normalize(offset);
}

const char* site_label(scene_id id) {
    switch (id) {
    case scene_id::fleet: return "FLEET";
    case scene_id::station: return "STATION";
    case scene_id::gate: return "GATE";
    case scene_id::belt: return "BELT";
    case scene_id::cygnus_gate: return "GATE";
    case scene_id::cygnus_relay: return "RELAY";
    case scene_id::cygnus_shoal: return "SHOAL";
    case scene_id::cygnus_periapsis: return "PERIAPSIS";
    case scene_id::cygnus_picket: return "PICKET";
    case scene_id::kepler_relic: return "RELIC";
    case scene_id::cygnus_data: return "DATA";
    case scene_id::cygnus_combat: return "OUTPOST";
    case scene_id::kepler_patrol: return "PATROL";
    case scene_id::cygnus_cache: return "CACHE";
    case scene_id::station_interior: return "DOCK";
    }
    return "GRID";
}
