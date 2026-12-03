#pragma once

#include <raylib.h>

#include "scenes/scene_id.hpp"

// Site layout inside KEPLER. Positions are expressed in the compressed map
// scale (kWarpCorridorDistance == 10 AU); anchors use the real 10 AU distance
// so their labels read correctly.
Vector3 site_anchor_position(scene_id from, scene_id to);
Vector3 site_map_position(scene_id from, scene_id to);
const char* site_label(scene_id id);

Vector3 site_direction(scene_id from, scene_id to);
