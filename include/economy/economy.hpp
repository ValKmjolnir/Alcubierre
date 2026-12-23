#pragma once

#include "scenes/scene_id.hpp"

class station_storage;

enum class item_kind {
    ore,
    refined,
    weapon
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
