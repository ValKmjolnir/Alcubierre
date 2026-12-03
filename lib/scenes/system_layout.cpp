#include "scenes/system_layout.hpp"

#include <raymath.h>

#include "scenes/warp_path.hpp"

namespace {

constexpr float kBeltMapDistance = 16000.0f;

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

Vector3 site_direction(scene_id from, scene_id to) {
    const Vector3 delta = Vector3Subtract(map_position(to), map_position(from));
    if (Vector3Length(delta) < 0.001f) {
        return { 0.0f, 0.0f, 1.0f };
    }
    return Vector3Normalize(delta);
}

Vector3 site_anchor_position(scene_id from, scene_id to) {
    return Vector3Scale(site_direction(from, to), kWarpRouteDistance);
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
