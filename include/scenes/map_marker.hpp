#pragma once

#include <raylib.h>

#include "scenes/scene_id.hpp"

enum class map_marker_kind {
    player,
    hostile,
    friendly,
    station,
    gate,
    planet,
    star,
    site,
    signal,
    anomaly
};

// One labelled point on the star map. Positions are world coordinates; the map
// projects their XZ plane top-down. Site markers carry the real distance from
// the current site, which the schematic compass layout cannot express.
struct map_marker {
    Vector3 position { 0.0f, 0.0f, 0.0f };
    const char* label = "";
    map_marker_kind kind = map_marker_kind::site;
    float yaw_deg = 0.0f;
    float distance_au = 0.0f;
    scene_id destination = scene_id::fleet;
    int signal_index = -1;
    bool warpable = false;
};
