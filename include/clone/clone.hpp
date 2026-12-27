#pragma once

#include "scenes/scene_id.hpp"
#include "skills/skill.hpp"

class station_storage;

enum class implant_slot : int {
    weapon = 0,
    mining,
    defense,
    capacitor,
    neural
};

constexpr int kImplantSlotCount = 5;
constexpr int kImplantTierCount = 3;
constexpr int kCloneUpdateCost = 500;

struct implant_def {
    const char* id;
    const char* name;
    const char* description;
    implant_slot slot;
    int tier;
    float bonus;
    int buy_price;
    int sell_price;
};

const implant_def* implant_definitions();
int implant_definition_count();
const implant_def* find_implant(const char* id);
const char* implant_slot_name(implant_slot slot);
const char* implant_bonus_label(implant_slot slot);

struct clone_state {
    scene_id home_station = scene_id::station;
    const char* implants[kImplantSlotCount] = {};
};

struct implant_bonuses {
    float weapon_damage_mult = 1.0f;
    float mining_yield_mult = 1.0f;
    float repair_mult = 1.0f;
    float capacitor_capacity_mult = 1.0f;
    float training_speed_mult = 1.0f;
};

bool clone_station_valid(scene_id station);
void clone_state_init(clone_state& state);
const char* clone_implant_in_slot(const clone_state& state,
                                  implant_slot slot);
const implant_def* clone_implant_def(const clone_state& state,
                                     implant_slot slot);
bool clone_can_install(const clone_state& state,
                       const station_storage& storage, scene_id station,
                       const char* implant_id);
bool clone_install(clone_state& state, station_storage& storage,
                   scene_id station, const char* implant_id);
bool clone_can_remove(const clone_state& state, implant_slot slot);
bool clone_remove(clone_state& state, station_storage& storage,
                  scene_id station, implant_slot slot);
void clone_clear_implants(clone_state& state);
bool clone_can_update_home(const clone_state& state, int aurels,
                           scene_id station);
bool clone_update_home(clone_state& state, int& aurels, scene_id station);
implant_bonuses implant_bonuses_for(const clone_state& state);
void apply_implant_bonuses(const clone_state& state, skill_bonuses& bonuses);
