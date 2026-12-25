#pragma once

#include <raylib.h>

#include <vector>

#include "combat/weapon_def.hpp"

enum class ship_size {
    capsule,
    frigate,
    destroyer,
    cruiser,
    battlecruiser,
    battleship,
    carrier,
    dreadnought,
    supercarrier,
    titan
};

enum class hull_visual {
    procedural_titan,
    glb
};

struct ship_durability {
    float shield;
    float armor;
    float structure;
};

struct weapon_runtime_state {
    float cooldown = 0.0f;
    float beam_damage_timer = 0.0f;
    float cycle_progress = 0.0f;
    float heat = 0.0f;
    float integrity = 1.0f;
    bool online = true;
    bool overloaded = false;
    bool cycling = false;
};

struct ship_runtime_state {
    ship_durability health {};
    float capacitor = 0.0f;
    std::vector<weapon_runtime_state> weapons;
    float warp_in_elapsed = 0.0f;
    bool warp_in_active = false;
};

// Hull-local frame in world units: +Y up, -Z nose. Yaw is a half-angle around
// forward; pitch is measured toward the hardpoint's up axis.
struct hardpoint_def {
    Vector3 position;
    Vector3 forward;
    Vector3 up;
    weapon_size size;
    float yaw_arc_deg;
    float pitch_min_deg;
    float pitch_max_deg;
};

struct ship_class_def {
    const char* id;
    const char* name;
    ship_size size;
    float length;
    hull_visual visual;
    const char* model_path;
    float model_target_length;
    ship_durability durability;
    std::vector<hardpoint_def> hardpoints;
    float capacitor = 400.0f;
    float capacitor_recharge = 12.0f;

    // Conventional sub-warp movement, in world units (1 unit = 10 m).
    float max_speed = 40.0f;
    float acceleration = 40.0f;
    float turn_rate_deg = 45.0f;
    bool hangar_ship = true;
    float scan_resolution = 620.0f;
    float signature_radius = 40.0f;

    // Drone bay volume (stowed drones) and control bandwidth (launched drones).
    float drone_bay = 0.0f;
    float drone_bandwidth = 0.0f;
};

const ship_class_def* ship_class_catalog();
int ship_class_catalog_size();
const ship_class_def* find_ship_class(const char* id);
bool ship_size_is_capital(ship_size size);
