#pragma once

#include <raylib.h>

#include "scenes/scene_id.hpp"

// Site layout inside a star system. Map markers keep the compressed compass
// layout (kWarpCorridorDistance), while anchors sit at the real distance of the
// pair so their labels read correctly.
Vector3 site_map_coordinate(scene_id id);
Vector3 site_anchor_position(scene_id from, scene_id to);
Vector3 site_map_position(scene_id from, scene_id to);
const char* site_label(scene_id id);

Vector3 site_direction(scene_id from, scene_id to);

// Where the star of a site's system sits in that site's scene space. Scenes put
// the player at the site origin, so every site sees the star from its own side
// of the system: the fleet looks straight at it, the belt on the far side looks
// back past it. The value is an offset, not a real distance -- the layout is the
// same compressed compass the star map draws.
Vector3 site_star_position(scene_id site);
Vector3 site_star_direction(scene_id site);

// CYGNUS has no star: the black hole is its system anchor. Every CYGNUS site
// sees it from its own side of the compass, the same way KEPLER sites see
// their star. Only call these for CYGNUS sites.
Vector3 site_black_hole_position(scene_id site);
Vector3 site_black_hole_direction(scene_id site);

// Real distance between two sites of one system, in AU.
float site_distance_au(scene_id from, scene_id to);
