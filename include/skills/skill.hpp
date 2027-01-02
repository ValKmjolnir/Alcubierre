#pragma once

#include <vector>

constexpr int kSkillMaxLevel = 5;
constexpr int kSkillMaxQueue = 5;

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
    skill_mining_drone_operation,
    skill_frigate_piloting,
    skill_destroyer_piloting,
    skill_cruiser_piloting,
    skill_battlecruiser_piloting,
    skill_battleship_piloting,
    skill_carrier_piloting,
    skill_dreadnought_piloting,
    skill_supercarrier_piloting,
    skill_titan_piloting,
    skill_count
};

enum class ship_size;
struct ship_class_def;

struct skill_prerequisite {
    int skill = -1;
    int level = 1;
};

struct skill_def {
    const char* id;
    const char* name;
    const char* description;
    float bonus_per_level;
    float base_seconds;
    skill_prerequisite prereqs[2];
    int prereq_count = 0;
};

const skill_def* skill_definitions();
int skill_definition_count();
int skill_index_for_id(const char* id);

enum class skill_series {
    general = 0,
    drones,
    piloting
};
skill_series skill_series_for(int index);

struct skill_progress {
    int level = 0;
    float elapsed = 0.0f;
};

// One active training slot plus a queue of skills that start once the active
// skill reaches max level. Switching skills keeps partial progress.
struct skill_state {
    std::vector<skill_progress> skills;
    int active_skill = -1;
    std::vector<int> queue;
};

void skill_state_init(skill_state& state);
int skill_level(const skill_state& state, int index);
float skill_progress_fraction(const skill_state& state, int index);
float skill_seconds_to_next(const skill_state& state, int index);
int skill_active(const skill_state& state);
bool skill_prerequisites_met(const skill_state& state, int index);
bool skill_can_train(const skill_state& state, int index);
bool skill_start_training(skill_state& state, int index);
bool skill_is_queued(const skill_state& state, int index);
// Number of queued levels for one skill; each entry trains one level.
int skill_queued_levels(const skill_state& state, int index);
// Returns the 1-based queue position, or 0 when not queued.
int skill_queue_position(const skill_state& state, int index);
int skill_queue_size(const skill_state& state);
// True when another level of this skill fits in the training queue.
bool skill_can_queue_more(const skill_state& state, int index);
// Level that a new queue entry for this skill would train, or 0 when full.
int skill_next_queued_level(const skill_state& state, int index);
bool skill_queue_add(skill_state& state, int index);
bool skill_queue_remove(skill_state& state, int index);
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
    float mining_drone_yield_mult = 1.0f;
    float training_speed_mult = 1.0f;
};

skill_bonuses skill_bonuses_for(const skill_state& state);

// Ship piloting skills: the capsule and starter corvette need no skill; every
// other ship class requires its corresponding piloting skill at LV 1.
int ship_piloting_skill_for_size(ship_size size);
bool ship_class_requires_piloting(const ship_class_def& cls);
bool ship_can_be_piloted(const skill_state& state, const ship_class_def& cls);
void apply_piloting_bonuses(skill_bonuses& bonuses, const skill_state& state,
                            const ship_class_def& cls);
