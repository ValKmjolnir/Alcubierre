#pragma once

#include <vector>

#include "reputation/reputation.hpp"
#include "scenes/scene_id.hpp"

class station_storage;

enum class contract_kind {
    item_exchange,
    courier
};

enum class contract_status {
    available,
    active,
    completed
};

struct contract_def {
    const char* id;
    const char* title;
    const char* description;
    contract_kind kind;
    scene_id station;
    scene_id destination;
    const char* item_id;
    int item_count;
    int price;
    int reward;
    int collateral;
    float deadline;
    int min_standing;
};

constexpr float kContractRestockSeconds = 3600.0f;

const contract_def* contract_definitions();
int contract_definition_count();

struct contract_entry {
    contract_status status = contract_status::available;
    float remaining = 0.0f;
};

struct contract_state {
    std::vector<contract_entry> entries;
};

void contract_state_init(contract_state& state);
const contract_entry& contract_entry_for(const contract_state& state,
                                         int index);
bool contract_visible_at(const contract_state& state, scene_id station,
                         int index);
bool contract_unlocked(const contract_def& def,
                       const reputation_state& reputation);
bool contract_can_accept(const contract_state& state,
                         const station_storage& storage, int aurels,
                         const reputation_state& reputation,
                         scene_id station, int index);
bool contract_accept(contract_state& state, station_storage& storage,
                     int& aurels, const reputation_state& reputation,
                     scene_id station, int index);
bool contract_can_complete(const contract_state& state,
                           const station_storage& storage,
                           const reputation_state& reputation,
                           scene_id station, int index);
bool contract_complete(contract_state& state, station_storage& storage,
                       int& aurels, reputation_state& reputation,
                       scene_id station, int index);
bool contract_advance(contract_state& state, float dt);
