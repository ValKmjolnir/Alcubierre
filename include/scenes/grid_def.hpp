#pragma once

#include <raylib.h>

#include <vector>

#include "scenes/map_marker.hpp"
#include "scenes/scene_id.hpp"
#include "ship/ship_relation.hpp"

enum class grid_object_kind {
    star,
    planet,
    station,
    gate,
    asteroid_field,
    black_hole
};

// One placeable object. Only the fields for its kind are read, so the same
// struct can describe every object type a grid can contain.
struct grid_object_spec {
    grid_object_kind kind = grid_object_kind::star;
    Vector3 position {};
    float yaw_deg = 0.0f;

    // star / black hole
    Color light_color { 255, 190, 155, 255 };
    float intensity = 10.0f;
    float scale = 1000.0f;

    // planet
    const char* texture = nullptr;
    Color atmosphere { 0, 0, 0, 0 };
    Color sun_color { 255, 255, 255, 255 };
    float radius = 0.0f;
    float day_seconds = 0.0f;
    float axial_tilt_degrees = 0.0f;
    float ring_inner_radius = 0.0f;
    float ring_outer_radius = 0.0f;
    Color ring_color { 224, 204, 168, 255 };
    Vector3 sun_direction {};

    // asteroid field
    unsigned int seed = 0;

    // station / gate
    const char* model = nullptr;
    float model_length = 0.0f;
};

struct grid_anchor_spec {
    Vector3 position {};
    const char* label = "";
    scene_id destination = scene_id::fleet;
};

struct grid_ship_spec {
    const char* ship_class = "corvette_glb";
    Vector3 position {};
    float yaw_deg = 0.0f;
    std::vector<const char*> weapons;
    ship_relation relation = ship_relation::hostile;
    bool aim_at_player = false;
    bool auto_engage = false;

    bool warp_in = false;
    Vector3 warp_in_start {};
    Vector3 warp_in_end {};
    float warp_in_yaw_deg = 0.0f;
};

// A whole site, described as data. Adding a grid means adding one of these
// (today a C++ table entry, later a parsed grid file); grid_scene builds it.
struct grid_def {
    scene_id id = scene_id::fleet;
    const char* region = "VERGE";
    const char* system = "KEPLER";
    const char* site = "GRID";

    Vector3 spawn {};
    float spawn_yaw_deg = 0.0f;
    const char* ship_class = "corvette_glb";
    std::vector<const char*> player_weapons;

    std::vector<grid_object_spec> objects;
    std::vector<grid_anchor_spec> anchors;
    std::vector<map_marker> markers;
    std::vector<grid_ship_spec> ships;
};

const grid_def& grid_def_for(scene_id id);
