#include "scenes/system_layout.hpp"

#include <raymath.h>

#include "scenes/warp_path.hpp"

namespace {

constexpr float kBeltMapDistance = 16000.0f;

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
