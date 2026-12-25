#pragma once

#include <vector>

constexpr int kSkillMaxLevel = 5;

enum skill_id {
    skill_mining = 0,
    skill_gunnery,
    skill_capacitor_management,
    skill_capacitor_systems_operation,
    skill_navigation,
    skill_targeting,
    skill_astrometrics,
    skill_repair_systems,
    skill_drones,
    skill_drone_interfacing,
    skill_drone_durability,
    skill_drone_navigation,
    skill_drone_avionics,
    skill_light_drone_operation,
    skill_medium_drone_operation,
    skill_heavy_drone_operation,
    skill_count
};

struct skill_def {
    const char* id;
    const char* name;
    const char* description;
    float bonus_per_level;
    float base_seconds;
};

const skill_def* skill_definitions();
int skill_definition_count();
int skill_index_for_id(const char* id);

struct skill_progress {
    int level = 0;
    float elapsed = 0.0f;
};

// One active training slot; switching skills keeps the partial progress of
// the previous skill.
struct skill_state {
    std::vector<skill_progress> skills;
    int active_skill = -1;
};

void skill_state_init(skill_state& state);
int skill_level(const skill_state& state, int index);
float skill_progress_fraction(const skill_state& state, int index);
float skill_seconds_to_next(const skill_state& state, int index);
int skill_active(const skill_state& state);
bool skill_start_training(skill_state& state, int index);
// Returns true when the active skill gained at least one level.
bool skill_update(skill_state& state, float dt);

struct skill_bonuses {
    float mining_yield_mult = 1.0f;
    float weapon_damage_mult = 1.0f;
    float capacitor_capacity_mult = 1.0f;
    float capacitor_recharge_mult = 1.0f;
    float max_speed_mult = 1.0f;
    float lock_time_mult = 1.0f;
    float scan_speed_mult = 1.0f;
    float repair_mult = 1.0f;
    int max_active_drones = 0;
    float drone_damage_mult = 1.0f;
    float drone_durability_mult = 1.0f;
    float drone_speed_mult = 1.0f;
    float drone_control_range_mult = 1.0f;
    float light_drone_damage_mult = 1.0f;
    float medium_drone_damage_mult = 1.0f;
    float heavy_drone_damage_mult = 1.0f;
};

skill_bonuses skill_bonuses_for(const skill_state& state);
