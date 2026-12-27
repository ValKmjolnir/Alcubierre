#pragma once

#include <vector>

#include "reputation/reputation.hpp"
#include "scenes/scene_id.hpp"

class station_storage;

enum class mission_kind {
    combat,
    supply,
    courier
};

enum class mission_status {
    available,
    active,
    ready,
    completed
};

struct mission_def {
    const char* id;
    const char* title;
    const char* description;
    mission_kind kind;
    scene_id site;
    const char* item_id;
    int required_count;
    int reward_aurels;
    const char* reward_item;
    int reward_item_count;
    faction_id faction;
    int min_standing;
};

const mission_def* mission_definitions();
int mission_definition_count();

struct mission_entry {
    mission_status status = mission_status::available;
    int progress = 0;
};

struct mission_state {
    std::vector<mission_entry> entries;
};

void mission_state_init(mission_state& state);
mission_status mission_status_for(const mission_state& state, int index,
                                  const station_storage& storage);
int mission_progress(const mission_state& state, int index,
                     const station_storage& storage);
bool mission_unlocked(const mission_def& def,
                      const reputation_state& reputation);
int mission_reward(const mission_def& def,
                   const reputation_state& reputation);
bool mission_can_accept(const mission_state& state, int index,
                        const reputation_state& reputation);
bool mission_accept(mission_state& state, int index,
                    const reputation_state& reputation);
void mission_on_hostile_destroyed(mission_state& state, scene_id site);
bool mission_claim(mission_state& state, int index, station_storage& storage,
                   int& aurels, scene_id claim_station,
                   reputation_state& reputation);
