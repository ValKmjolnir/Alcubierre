#pragma once

enum class drone_size {
    light,
    medium,
    heavy
};

enum class drone_role {
    combat,
    mining
};

struct drone_def {
    const char* id;
    const char* name;
    drone_size size;
    float volume;
    float bandwidth;
    float max_speed;
    float acceleration;
    float orbit_radius;
    float weapon_range;
    float damage;
    float cooldown;
    float shield;
    float armor;
    float structure;
    float shield_regen;
    const char* model_path;
    float model_length;
    drone_role role = drone_role::combat;
    float mining_yield = 0.0f;
    float mining_cycle_seconds = 0.0f;
};

const drone_def* drone_definitions();
int drone_definition_count();
const drone_def* find_drone(const char* id);
const char* drone_size_label(drone_size size);
