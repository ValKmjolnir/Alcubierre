#include "scenes/system_layout.hpp"

#include <raymath.h>

#include "scenes/warp_path.hpp"

namespace {

constexpr float kBeltMapDistance = 16000.0f;

// Compressed compass anchor of KEPLER's star. It shares the site scale, so the
// star sits between the fleet and the belt: the belt is on the far side of it.
// A new system adds its own anchor here and returns it from star_anchor().
constexpr Vector3 kKeplerStarPosition { 0.0f, 50.0f, 3000.0f };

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
};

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
    default:
        return { 0.0f, 0.0f, 0.0f };
    }
}

Vector3 star_anchor(scene_id site) {
    switch (site) {
    case scene_id::fleet:
    case scene_id::station:
    case scene_id::gate:
    case scene_id::belt:
        return kKeplerStarPosition;
    case scene_id::blackhole:
        // CYGNUS is anchored by its black hole and has no star.
        return Vector3 { 0.0f, 0.0f, 0.0f };
    }
    return Vector3 { 0.0f, 0.0f, 0.0f };
}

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

const char* site_label(scene_id id) {
    switch (id) {
    case scene_id::fleet: return "FLEET";
    case scene_id::station: return "STATION";
    case scene_id::gate: return "GATE";
    case scene_id::belt: return "BELT";
    case scene_id::blackhole: return "GATE";
    }
    return "GRID";
}
