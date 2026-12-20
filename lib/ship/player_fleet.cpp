#include "ship/player_fleet.hpp"

#include "combat/weapon_def.hpp"
#include "ship/ship_class.hpp"

namespace {

const std::vector<std::string>& corvette_default_loadout() {
    static const std::vector<std::string> loadout {
        "pulse_laser_s", "autocannon_s", "shield_restorer_s", "armor_repairer_s"
    };
    return loadout;
}

} // namespace

player_fleet::player_fleet() {
    const ship_class_def* classes = ship_class_catalog();
    const int count = ship_class_catalog_size();
    for (int i = 0; i < count; i++) {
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
