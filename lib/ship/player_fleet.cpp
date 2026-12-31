#include "ship/player_fleet.hpp"

#include "combat/weapon_def.hpp"
#include "drone/drone.hpp"
#include "economy/economy.hpp"
#include "ship/ship_class.hpp"

int player_fleet_drone_count(const player_ship_state& state,
                             const char* drone_id) {
    if (!drone_id) {
        return 0;
    }
    int count = 0;
    for (const player_drone_state& drone : state.drones) {
        if (drone.drone_id == drone_id) {
            count++;
        }
    }
    return count;
}

float player_fleet_drone_bay_used(const player_ship_state& state) {
    float used = 0.0f;
    for (const player_drone_state& entry : state.drones) {
        const drone_def* def = find_drone(entry.drone_id.c_str());
        if (def) {
            used += def->volume;
        }
    }
    return used;
}

float player_fleet_drone_bay_capacity(const player_ship_state& state) {
    const ship_class_def* cls =
        find_ship_class(state.class_id.c_str());
    return cls ? cls->drone_bay : 0.0f;
}

bool player_fleet_can_add_drone(const player_ship_state& state,
                                const char* drone_id) {
    const drone_def* def = find_drone(drone_id);
    if (!def || def->volume <= 0.0f) {
        return false;
    }
    const float capacity = player_fleet_drone_bay_capacity(state);
    if (capacity <= 0.0f) {
        return false;
    }
    return player_fleet_drone_bay_used(state) + def->volume
        <= capacity + 1e-4f;
}

bool player_fleet_add_drone(player_ship_state& state, const char* drone_id) {
    if (!player_fleet_can_add_drone(state, drone_id)) {
        return false;
    }
    const drone_def* def = find_drone(drone_id);
    player_drone_state entry;
    entry.drone_id = def->id;
    entry.health = { def->shield, def->armor, def->structure };
    state.drones.push_back(std::move(entry));
    return true;
}

bool player_fleet_remove_drone(player_ship_state& state,
                               const char* drone_id) {
    if (!drone_id) {
        return false;
    }
    for (auto it = state.drones.begin(); it != state.drones.end(); ++it) {
        if (it->drone_id == drone_id) {
            state.drones.erase(it);
            return true;
        }
    }
    return false;
}

namespace {

const std::vector<std::string>& corvette_default_loadout() {
    static const std::vector<std::string> loadout {
        "pulse_laser_s", "autocannon_s", "shield_restorer_s", "armor_repairer_s"
    };
    return loadout;
}

} // namespace

bool ship_station_valid(scene_id station) {
    return station == scene_id::station || station == scene_id::cygnus_relay;
}

int player_fleet_ships_at(const player_fleet& fleet, scene_id station) {
    int count = 0;
    for (int i = 0; i < fleet.size(); i++) {
        if (fleet.at(i).station == station) {
            count++;
        }
    }
    return count;
}

player_fleet::player_fleet() {
    const ship_class_def* classes = ship_class_catalog();
    const int count = ship_class_catalog_size();
    for (int i = 0; i < count; i++) {
        if (!classes[i].hangar_ship) {
            continue;
        }
        player_ship_state state;
        state.class_id = classes[i].id;
        if (state.class_id == "corvette_glb") {
            state.weapons = corvette_default_loadout();
        }
        ships_.push_back(std::move(state));
    }
}

bool player_fleet::set_active(int index) {
    if (index < 0 || index >= static_cast<int>(ships_.size())) {
        return false;
    }
    active_ = index;
    return true;
}

bool player_fleet::remove(int index) {
    if (index < 0 || index >= static_cast<int>(ships_.size())) {
        return false;
    }
    ships_.erase(ships_.begin() + index);
    if (active_ > index) {
        active_--;
    } else if (active_ == index) {
        active_ = -1;
    }
    if (active_ >= static_cast<int>(ships_.size())) {
        active_ = -1;
    }
    return true;
}

void player_fleet::replace_ships(std::vector<player_ship_state> ships,
                                 int active) {
    ships_ = std::move(ships);
    if (ships_.empty()) {
        active_ = -1;
        return;
    }
    if (active == -1) {
        active_ = -1;
        return;
    }
    if (active < 0 || active >= static_cast<int>(ships_.size())) {
        active_ = 0;
        return;
    }
    active_ = active;
}

bool player_fleet::add_ship(const char* class_id, scene_id station) {
    const ship_class_def* cls = find_ship_class(class_id);
    if (!cls || !cls->hangar_ship || !ship_station_valid(station)) {
        return false;
    }
    player_ship_state state;
    state.class_id = cls->id;
    state.station = station;
    if (state.class_id == "corvette_glb") {
        state.weapons = corvette_default_loadout();
    }
    ships_.push_back(std::move(state));
    return true;
}

bool player_fleet_fit_weapon(player_ship_state& state, int slot_index,
                             const char* weapon_id) {
    if (!weapon_id) {
        return false;
    }
    const ship_class_def* cls = find_ship_class(state.class_id.c_str());
    if (!cls) {
        return false;
    }
    if (slot_index < 0
        || slot_index >= static_cast<int>(cls->hardpoints.size())) {
        return false;
    }
    const weapon_def* weapon = find_weapon(weapon_id);
    if (!weapon) {
        return false;
    }
    if (!weapon_fits(cls->hardpoints[slot_index].size, weapon->size)) {
        return false;
    }
    if (state.weapons.size() < cls->hardpoints.size()) {
        state.weapons.resize(cls->hardpoints.size());
    }
    state.weapons[slot_index] = weapon_id;
    return true;
}

bool cargo_add(std::vector<cargo_entry>& items, const char* item_id,
               int count) {
    if (!item_id || count <= 0) {
        return false;
    }
    if (!find_item(item_id)) {
        return false;
    }
    for (cargo_entry& entry : items) {
        if (entry.item_id == item_id) {
            entry.count += count;
            return true;
        }
    }
    items.push_back(cargo_entry { item_id, count });
    return true;
}

bool cargo_remove(std::vector<cargo_entry>& items, const char* item_id,
                  int count) {
    if (!item_id || count <= 0) {
        return false;
    }
    for (auto it = items.begin(); it != items.end(); ++it) {
        if (it->item_id != item_id) {
            continue;
        }
        if (it->count < count) {
            return false;
        }
        it->count -= count;
        if (it->count == 0) {
            items.erase(it);
        }
        return true;
    }
    return false;
}

int cargo_count(const std::vector<cargo_entry>& items, const char* item_id) {
    if (!item_id) {
        return 0;
    }
    for (const cargo_entry& entry : items) {
        if (entry.item_id == item_id) {
            return entry.count;
        }
    }
    return 0;
}

bool player_fleet_add_cargo(player_ship_state& state, const char* item_id,
                            int count) {
    return cargo_add(state.cargo, item_id, count);
}

bool player_fleet_remove_cargo(player_ship_state& state,
                               const char* item_id, int count) {
    return cargo_remove(state.cargo, item_id, count);
}

int player_fleet_cargo_count(const player_ship_state& state,
                             const char* item_id) {
    return cargo_count(state.cargo, item_id);
}

bool player_fleet_clear_weapon(player_ship_state& state, int slot_index) {
    const ship_class_def* cls = find_ship_class(state.class_id.c_str());
    if (!cls) {
        return false;
    }
    if (slot_index < 0
        || slot_index >= static_cast<int>(cls->hardpoints.size())) {
        return false;
    }
    if (slot_index < static_cast<int>(state.weapons.size())) {
        state.weapons[slot_index].clear();
    }
    return true;
}
