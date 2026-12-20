#include "ship/player_fleet.hpp"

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
