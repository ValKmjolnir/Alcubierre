#include "economy/economy.hpp"

#include <raylib.h>

#include <vector>

#include "combat/weapon_def.hpp"
#include "ship/station_storage.hpp"

namespace {

int weapon_buy_price(const weapon_def& weapon) {
    int base = 120;
    switch (weapon.size) {
    case weapon_size::small: base = 120; break;
    case weapon_size::medium: base = 600; break;
    case weapon_size::large: base = 2400; break;
    case weapon_size::capital: base = 9000; break;
    }
    switch (weapon.category) {
    case weapon_category::offensive: return base;
    case weapon_category::defensive: return base * 80 / 100;
    case weapon_category::support: return base * 90 / 100;
    case weapon_category::mining: return base * 90 / 100;
    }
    return base;
}

const std::vector<item_def>& catalog() {
    static const std::vector<item_def> items = [] {
        std::vector<item_def> out;
        out.push_back({ "iron_ore", "Iron Ore", item_kind::ore, 8, 5 });
        out.push_back({ "titanium_ore", "Titanium Ore", item_kind::ore, 16, 10 });
        out.push_back({ "iron_ingot", "Iron Ingot", item_kind::refined, 24, 15 });
        out.push_back({ "titanium_ingot", "Titanium Ingot", item_kind::refined, 52, 34 });
        const weapon_def* weapons = weapon_catalog();
        const int count = weapon_catalog_size();
        for (int i = 0; i < count; i++) {
            const int buy = weapon_buy_price(weapons[i]);
            out.push_back({
                weapons[i].id, weapons[i].name, item_kind::weapon,
                buy, buy * 60 / 100
            });
        }
        return out;
    }();
    return items;
}

const refinery_recipe kRecipes[] = {
    { "iron_ore", "iron_ingot", 2 },
    { "titanium_ore", "titanium_ingot", 2 },
};

constexpr int kRecipeCount =
    static_cast<int>(sizeof(kRecipes) / sizeof(kRecipes[0]));

const refinery_recipe* find_recipe(const char* ore_id) {
    if (!ore_id) {
        return nullptr;
    }
    for (int i = 0; i < kRecipeCount; i++) {
        if (TextIsEqual(kRecipes[i].ore_id, ore_id)) {
            return &kRecipes[i];
        }
    }
    return nullptr;
}

}

const item_def* item_catalog() {
    return catalog().data();
}

int item_catalog_size() {
    return static_cast<int>(catalog().size());
}

const item_def* find_item(const char* id) {
    if (!id) {
        return nullptr;
    }
    const std::vector<item_def>& items = catalog();
    for (const item_def& item : items) {
        if (TextIsEqual(item.id, id)) {
            return &item;
        }
    }
    return nullptr;
}

const char* item_kind_label(item_kind kind) {
    switch (kind) {
    case item_kind::ore: return "ORE";
    case item_kind::refined: return "REFINED";
    case item_kind::weapon: return "WEAPON";
    }
    return "--";
}

const refinery_recipe* refinery_recipes() {
    return kRecipes;
}

int refinery_recipe_count() {
    return kRecipeCount;
}

int refinery_batches(const station_storage& storage, scene_id station,
                     const char* ore_id) {
    const refinery_recipe* recipe = find_recipe(ore_id);
    if (!recipe) {
        return 0;
    }
    const int owned = storage.cargo_count(station, recipe->ore_id);
    return owned / recipe->ore_per_ingot;
}

int refinery_refine_all(station_storage& storage, scene_id station,
                        const char* ore_id) {
    const refinery_recipe* recipe = find_recipe(ore_id);
    if (!recipe) {
        return 0;
    }
    const int batches = refinery_batches(storage, station, recipe->ore_id);
    if (batches <= 0) {
        return 0;
    }
    if (!storage.remove_cargo(
            station, recipe->ore_id, batches * recipe->ore_per_ingot)) {
        return 0;
    }
    if (!storage.add_cargo(station, recipe->output_id, batches)) {
        storage.add_cargo(
            station, recipe->ore_id, batches * recipe->ore_per_ingot);
        return 0;
    }
    return batches;
}

bool market_buy(station_storage& storage, scene_id station, int& aurels,
                const char* item_id, int quantity) {
    const item_def* item = find_item(item_id);
    if (!item || quantity <= 0) {
        return false;
    }
    const int cost = item->buy_price * quantity;
    if (aurels < cost) {
        return false;
    }
    if (!storage.add_cargo(station, item->id, quantity)) {
        return false;
    }
    aurels -= cost;
    return true;
}

bool market_sell(station_storage& storage, scene_id station, int& aurels,
                 const char* item_id, int quantity) {
    const item_def* item = find_item(item_id);
    if (!item || quantity <= 0) {
        return false;
    }
    if (storage.cargo_count(station, item->id) < quantity) {
        return false;
    }
    if (!storage.remove_cargo(station, item->id, quantity)) {
        return false;
    }
    aurels += item->sell_price * quantity;
    return true;
}
