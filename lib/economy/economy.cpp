#include "economy/economy.hpp"

#include <raylib.h>

#include <algorithm>
#include <deque>
#include <string>
#include <vector>

#include "combat/weapon_def.hpp"
#include "drone/drone.hpp"
#include "ship/player_fleet.hpp"
#include "ship/ship_class.hpp"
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

struct item_stack {
    int iron;
    int titanium;
    int components;
    float seconds;
};

item_stack blueprint_materials(const weapon_def& weapon) {
    item_stack c { 3, 1, 0, 5.0f };
    switch (weapon.size) {
    case weapon_size::small: c = { 3, 1, 0, 5.0f }; break;
    case weapon_size::medium: c = { 15, 5, 0, 15.0f }; break;
    case weapon_size::large: c = { 60, 20, 0, 45.0f }; break;
    case weapon_size::capital: c = { 220, 75, 0, 120.0f }; break;
    }
    int pct = 100;
    switch (weapon.category) {
    case weapon_category::offensive: pct = 100; break;
    case weapon_category::defensive: pct = 80; break;
    case weapon_category::support: pct = 90; break;
    case weapon_category::mining: pct = 90; break;
    }
    c.iron = std::max(1, c.iron * pct / 100);
    c.titanium = std::max(1, c.titanium * pct / 100);
    return c;
}

item_stack ship_materials(const ship_class_def& cls) {
    switch (cls.size) {
    case ship_size::capsule: return { 0, 0, 0, 0.0f };
    case ship_size::frigate: return { 30, 10, 1, 30.0f };
    case ship_size::destroyer: return { 70, 22, 2, 50.0f };
    case ship_size::cruiser: return { 150, 48, 4, 90.0f };
    case ship_size::battlecruiser: return { 230, 78, 6, 130.0f };
    case ship_size::battleship: return { 360, 125, 9, 200.0f };
    case ship_size::carrier: return { 600, 220, 15, 300.0f };
    case ship_size::dreadnought: return { 800, 300, 20, 360.0f };
    case ship_size::supercarrier: return { 1200, 480, 30, 480.0f };
    case ship_size::titan: return { 1900, 800, 45, 600.0f };
    }
    return { 30, 10, 1, 30.0f };
}

int ship_blueprint_price(const ship_class_def& cls) {
    const item_stack cost = ship_materials(cls);
    return (cost.iron * 24 + cost.titanium * 52 + cost.components * 44) * 2;
}

int drone_buy_price(const drone_def& drone) {
    if (drone.role == drone_role::mining) {
        return 180;
    }
    switch (drone.size) {
    case drone_size::light: return 120;
    case drone_size::medium: return 260;
    case drone_size::heavy: return 560;
    }
    return 120;
}

struct catalog_holder {
    std::deque<std::string> text;
    std::vector<item_def> items;
};

const catalog_holder& catalog_holder_instance() {
    static const catalog_holder holder = [] {
        catalog_holder h;
        h.items.push_back({ "iron_ore", "Iron Ore", item_kind::ore, 8, 5 });
        h.items.push_back({ "titanium_ore", "Titanium Ore", item_kind::ore, 16, 10 });
        h.items.push_back({ "iron_ingot", "Iron Ingot", item_kind::refined, 24, 15 });
        h.items.push_back({ "titanium_ingot", "Titanium Ingot", item_kind::refined, 52, 34 });
        h.items.push_back({ "metal_scraps", "Metal Scraps", item_kind::salvage, 12, 8 });
        h.items.push_back({ "damaged_components", "Damaged Components", item_kind::salvage, 44, 28 });
        h.items.push_back({ "relic_artifact", "Relic Artifact", item_kind::artifact, 120, 72 });
        h.items.push_back({ "data_artifact", "Data Artifact", item_kind::artifact, 90, 54 });
        h.items.push_back({ "probe_core", "Scanner Probe", item_kind::probe, 40, 24 });
        const drone_def* drones = drone_definitions();
        const int drone_count = drone_definition_count();
        for (int i = 0; i < drone_count; i++) {
            const int buy = drone_buy_price(drones[i]);
            h.items.push_back({
                drones[i].id, drones[i].name, item_kind::drone,
                buy, buy * 60 / 100
            });
        }
        const weapon_def* weapons = weapon_catalog();
        const int count = weapon_catalog_size();
        for (int i = 0; i < count; i++) {
            const int buy = weapon_buy_price(weapons[i]);
            h.items.push_back({
                weapons[i].id, weapons[i].name, item_kind::weapon,
                buy, buy * 60 / 100
            });
        }
        for (int i = 0; i < count; i++) {
            const int buy = weapon_buy_price(weapons[i]) * 3;
            h.text.push_back(std::string("bp_") + weapons[i].id);
            const char* id = h.text.back().c_str();
            h.text.push_back(std::string(weapons[i].name) + " Blueprint");
            const char* name = h.text.back().c_str();
            h.items.push_back({
                id, name, item_kind::blueprint, buy, buy * 60 / 100
            });
        }
        const ship_class_def* classes = ship_class_catalog();
        const int class_count = ship_class_catalog_size();
        for (int i = 0; i < class_count; i++) {
            if (!classes[i].hangar_ship) {
                continue;
            }
            const int buy = ship_blueprint_price(classes[i]);
            h.text.push_back(std::string("bp_") + classes[i].id);
            const char* id = h.text.back().c_str();
            h.text.push_back(std::string(classes[i].name) + " Blueprint");
            const char* name = h.text.back().c_str();
            h.items.push_back({
                id, name, item_kind::blueprint, buy, buy * 60 / 100
            });
        }
        return h;
    }();
    return holder;
}

const std::vector<item_def>& catalog() {
    return catalog_holder_instance().items;
}

struct recipe_holder {
    std::deque<std::string> text;
    std::vector<blueprint_recipe> recipes;
};

const recipe_holder& recipe_holder_instance() {
    static const recipe_holder holder = [] {
        recipe_holder h;
        const ship_class_def* classes = ship_class_catalog();
        const int class_count = ship_class_catalog_size();
        for (int i = 0; i < class_count; i++) {
            if (!classes[i].hangar_ship) {
                continue;
            }
            const item_stack cost = ship_materials(classes[i]);
            h.text.push_back(std::string("bp_") + classes[i].id);
            h.recipes.push_back({
                h.text.back().c_str(), classes[i].id, 1,
                cost.iron, cost.titanium, cost.components, cost.seconds
            });
        }
        const weapon_def* weapons = weapon_catalog();
        const int count = weapon_catalog_size();
        for (int i = 0; i < count; i++) {
            const item_stack cost = blueprint_materials(weapons[i]);
            h.text.push_back(std::string("bp_") + weapons[i].id);
            h.recipes.push_back({
                h.text.back().c_str(), weapons[i].id, 1,
                cost.iron, cost.titanium, cost.components, cost.seconds
            });
        }
        return h;
    }();
    return holder;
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
    case item_kind::blueprint: return "BLUEPRINT";
    case item_kind::salvage: return "SALVAGE";
    case item_kind::artifact: return "ARTIFACT";
    case item_kind::probe: return "PROBE";
    case item_kind::drone: return "DRONE";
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

const blueprint_recipe* blueprint_recipes() {
    return recipe_holder_instance().recipes.data();
}

int blueprint_recipe_count() {
    return static_cast<int>(recipe_holder_instance().recipes.size());
}

const blueprint_recipe* find_blueprint_recipe(const char* blueprint_id) {
    if (!blueprint_id) {
        return nullptr;
    }
    const std::vector<blueprint_recipe>& recipes =
        recipe_holder_instance().recipes;
    for (const blueprint_recipe& recipe : recipes) {
        if (TextIsEqual(recipe.blueprint_id, blueprint_id)) {
            return &recipe;
        }
    }
    return nullptr;
}

bool manufacturing_can_start(const manufacturing_state& state,
                             const station_storage& storage,
                             scene_id station,
                             const char* blueprint_id) {
    const blueprint_recipe* recipe = find_blueprint_recipe(blueprint_id);
    if (!recipe || state.job.active) {
        return false;
    }
    if (storage.cargo_count(station, recipe->blueprint_id) <= 0) {
        return false;
    }
    if (storage.cargo_count(station, "iron_ingot") < recipe->iron_ingots) {
        return false;
    }
    if (storage.cargo_count(station, "titanium_ingot")
        < recipe->titanium_ingots) {
        return false;
    }
    return recipe->damaged_components <= 0
        || storage.cargo_count(station, "damaged_components")
            >= recipe->damaged_components;
}

bool manufacturing_start(manufacturing_state& state,
                         station_storage& storage,
                         scene_id station,
                         const char* blueprint_id) {
    const blueprint_recipe* recipe = find_blueprint_recipe(blueprint_id);
    if (!recipe || !manufacturing_can_start(
            state, storage, station, blueprint_id)) {
        return false;
    }
    if (!storage.remove_cargo(
            station, "iron_ingot", recipe->iron_ingots)) {
        return false;
    }
    if (!storage.remove_cargo(
            station, "titanium_ingot", recipe->titanium_ingots)) {
        storage.add_cargo(station, "iron_ingot", recipe->iron_ingots);
        return false;
    }
    if (recipe->damaged_components > 0
        && !storage.remove_cargo(
            station, "damaged_components", recipe->damaged_components)) {
        storage.add_cargo(station, "iron_ingot", recipe->iron_ingots);
        storage.add_cargo(station, "titanium_ingot", recipe->titanium_ingots);
        return false;
    }
    state.job = {};
    state.job.active = true;
    state.job.station = station;
    state.job.blueprint_id = recipe->blueprint_id;
    state.job.output_id = recipe->output_id;
    state.job.output_count = recipe->output_count;
    state.job.duration = recipe->seconds;
    return true;
}

void manufacturing_update(manufacturing_state& state, float dt) {
    if (!state.job.active || dt <= 0.0f) {
        return;
    }
    state.job.elapsed = std::min(
        state.job.elapsed + dt, state.job.duration);
}

bool manufacturing_ready(const manufacturing_state& state, scene_id station) {
    return state.job.active && state.job.station == station
        && state.job.elapsed >= state.job.duration;
}

int manufacturing_claim(manufacturing_state& state,
                        station_storage& storage,
                        scene_id station,
                        player_fleet* fleet) {
    if (!manufacturing_ready(state, station)) {
        return 0;
    }
    const int count = state.job.output_count;
    const char* output_id = state.job.output_id;
    if (const ship_class_def* cls = find_ship_class(output_id)) {
        if (!cls->hangar_ship || !fleet || !fleet->add_ship(output_id)) {
            return 0;
        }
        state.job = {};
        return 1;
    }
    if (!storage.add_cargo(station, output_id, count)) {
        return 0;
    }
    state.job = {};
    return count;
}
