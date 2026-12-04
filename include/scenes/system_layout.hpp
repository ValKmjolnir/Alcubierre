#pragma once

#include <raylib.h>

#include "scenes/scene_id.hpp"

// Site layout inside KEPLER. Map markers keep the compressed compass layout
// (kWarpCorridorDistance), while anchors sit at the real distance of the pair
// so their labels read correctly.
Vector3 site_anchor_position(scene_id from, scene_id to);
Vector3 site_map_position(scene_id from, scene_id to);
const char* site_label(scene_id id);

Vector3 site_direction(scene_id from, scene_id to);

// Real distance between two sites of KEPLER, in AU.
float site_distance_au(scene_id from, scene_id to);
