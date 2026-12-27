#pragma once

#include <raylib.h>

#include <vector>

#include "ai/ship_ai.hpp"
#include "reputation/reputation.hpp"
#include "scenes/map_marker.hpp"
#include "scenes/scene_id.hpp"
#include "ship/ship_relation.hpp"

enum class grid_object_kind {
    star,
    planet,
    station,
    gate,
    asteroid_field,
    black_hole,
    container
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
    int field_rock_count = 220;
    int field_large_rock_count = 8;
    float field_inner_radius = 700.0f;
    float field_outer_radius = 4200.0f;
    float field_height_range = 520.0f;
    float field_fragment_fraction = 0.4f;
    float field_fragment_size_min = 3.0f;
    float field_fragment_size_max = 13.0f;
    float field_rock_size_min = 12.0f;
    float field_rock_size_max = 58.0f;
    float field_large_radius_min = 1200.0f;
    float field_large_radius_max = 3800.0f;
    float field_large_height_range = 240.0f;
    float field_large_size_min = 180.0f;
    float field_large_size_max = 340.0f;

    // station / gate / container
    const char* model = nullptr;
    float model_length = 0.0f;

    // container (exploration cache)
    unsigned int container_seed = 0;
    bool data_container = false;
};

struct grid_anchor_spec {
    Vector3 position {};
    const char* label = "";
    scene_id destination = scene_id::fleet;
    // Cross-system anchors are mounted on their stargate; keep displaying the
    // real inter-system distance on the label (0 = use world distance).
    float display_distance_ly = 0.0f;
};

struct grid_ship_spec {
    const char* ship_class = "corvette_glb";
    Vector3 position {};
    float yaw_deg = 0.0f;
    std::vector<const char*> weapons;
    ship_relation relation = ship_relation::hostile;
    faction_id faction = faction_id::none;
    bool aim_at_player = false;
    bool auto_engage = false;
    ship_ai_behavior ai_behavior = ship_ai_behavior::orbit;

    bool warp_in = false;
    Vector3 warp_in_start {};
    Vector3 warp_in_end {};
    float warp_in_yaw_deg = 0.0f;

    // Seconds to wait before restoring a destroyed ship; 0 leaves it dead.
    float respawn_seconds = 0.0f;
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
