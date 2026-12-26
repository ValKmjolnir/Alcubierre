#pragma once

#include "scenes/scene_id.hpp"

class station_storage;
class player_fleet;

enum class item_kind {
    ore,
    refined,
    weapon,
    blueprint,
    salvage,
    artifact,
    probe,
    drone
};

struct item_def {
    const char* id;
    const char* name;
    item_kind kind;
    int buy_price;
    int sell_price;
};

const item_def* item_catalog();
int item_catalog_size();
const item_def* find_item(const char* id);
const char* item_kind_label(item_kind kind);

struct refinery_recipe {
    const char* ore_id;
    const char* output_id;
    int ore_per_ingot;
};

const refinery_recipe* refinery_recipes();
int refinery_recipe_count();
int refinery_batches(const station_storage& storage, scene_id station,
                     const char* ore_id);
int refinery_refine_all(station_storage& storage, scene_id station,
                        const char* ore_id);

bool market_buy(station_storage& storage, scene_id station, int& aurels,
                const char* item_id, int quantity);
bool market_sell(station_storage& storage, scene_id station, int& aurels,
                 const char* item_id, int quantity);

struct blueprint_recipe {
    const char* blueprint_id;
    const char* output_id;
    int output_count;
    int iron_ingots;
    int titanium_ingots;
    int damaged_components;
    float seconds;
};

const blueprint_recipe* blueprint_recipes();
int blueprint_recipe_count();
const blueprint_recipe* find_blueprint_recipe(const char* blueprint_id);

struct manufacturing_job {
    bool active = false;
    scene_id station = scene_id::station;
    const char* blueprint_id = nullptr;
    const char* output_id = nullptr;
    int output_count = 0;
    float elapsed = 0.0f;
    float duration = 0.0f;
};

struct manufacturing_state {
    manufacturing_job job;
};

bool manufacturing_can_start(const manufacturing_state& state,
                             const station_storage& storage,
                             scene_id station,
                             const char* blueprint_id);
bool manufacturing_start(manufacturing_state& state,
                         station_storage& storage,
                         scene_id station,
                         const char* blueprint_id);
void manufacturing_update(manufacturing_state& state, float dt);
bool manufacturing_ready(const manufacturing_state& state, scene_id station);
int manufacturing_claim(manufacturing_state& state,
                        station_storage& storage,
                        scene_id station,
                        player_fleet* fleet = nullptr);
