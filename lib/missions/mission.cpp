#include "missions/mission.hpp"

#include <algorithm>

#include "ship/station_storage.hpp"

namespace {

const mission_def kMissions[] = {
    {
        "fleet_sweep",
        "Fleet Sweep",
        "Destroy 1 hostile ship in the FLEET site.",
        mission_kind::combat,
        scene_id::fleet,
        nullptr,
        1,
        1500,
        "damaged_components",
        2,
        faction_id::verge,
        0,
    },
    {
        "gate_clear",
        "Gate Clearance",
        "Destroy 2 hostile ships at the GATE.",
        mission_kind::combat,
        scene_id::gate,
        nullptr,
        2,
        2600,
        "pulse_laser_s",
        2,
        faction_id::verge,
        10,
    },
    {
        "iron_supply",
        "Iron Delivery",
        "Deliver 20 iron ore to KEPLER STATION storage.",
        mission_kind::supply,
        scene_id::station,
        "iron_ore",
        20,
        600,
        "iron_ingot",
        4,
        faction_id::verge,
        0,
    },
    {
        "salvage_parts",
        "Salvage Parts",
        "Deliver 4 damaged components to KEPLER STATION storage.",
        mission_kind::supply,
        scene_id::station,
        "damaged_components",
        4,
        900,
        nullptr,
        0,
        faction_id::verge,
        0,
    },
    {
        "titanium_run",
        "Titanium Run",
        "Deliver 15 titanium ingots to CYGNUS RELAY storage.",
        mission_kind::courier,
        scene_id::cygnus_relay,
        "titanium_ingot",
        15,
        2200,
        "pulse_laser_s",
        2,
        faction_id::cygnus,
        10,
    },
};

constexpr int kMissionCount =
    static_cast<int>(sizeof(kMissions) / sizeof(kMissions[0]));

bool has_active_mission(const mission_state& state) {
    for (const mission_entry& entry : state.entries) {
        if (entry.status == mission_status::active
            || entry.status == mission_status::ready) {
            return true;
        }
    }
    return false;
}

int storage_progress(const mission_state& state, int index,
                     const station_storage& storage) {
    if (index < 0 || index >= mission_definition_count()) {
        return 0;
    }
    const mission_def& def = kMissions[index];
    if (def.kind == mission_kind::combat) {
        const int progress = index < static_cast<int>(state.entries.size())
            ? state.entries[index].progress
            : 0;
        return std::min(progress, def.required_count);
    }
    if (!def.item_id) {
        return 0;
    }
    return std::min(
        storage.cargo_count(def.site, def.item_id), def.required_count);
}

}

const mission_def* mission_definitions() {
    return kMissions;
}

int mission_definition_count() {
    return kMissionCount;
}

void mission_state_init(mission_state& state) {
    state.entries.assign(kMissionCount, mission_entry {});
}

mission_status mission_status_for(const mission_state& state, int index,
                                  const station_storage& storage) {
    if (index < 0 || index >= static_cast<int>(state.entries.size())) {
        return mission_status::available;
    }
    const mission_entry& entry = state.entries[index];
    if (entry.status == mission_status::completed) {
        return mission_status::completed;
    }
    if (entry.status == mission_status::available) {
        return mission_status::available;
    }
    const mission_def& def = kMissions[index];
    const bool ready = def.kind == mission_kind::combat
        ? entry.progress >= def.required_count
        : storage_progress(state, index, storage) >= def.required_count;
    return ready ? mission_status::ready : mission_status::active;
}

int mission_progress(const mission_state& state, int index,
                     const station_storage& storage) {
    return storage_progress(state, index, storage);
}

bool mission_unlocked(const mission_def& def,
                      const reputation_state& reputation) {
    if (!faction_valid(def.faction)) {
        return true;
    }
    return reputation_standing(reputation, def.faction) >= def.min_standing;
}

int mission_reward(const mission_def& def,
                   const reputation_state& reputation) {
    int bonus_pct = 0;
    if (faction_valid(def.faction)) {
        const int standing = reputation_standing(reputation, def.faction);
        bonus_pct = std::clamp(standing / 2, 0, 25);
    }
    return def.reward_aurels * (100 + bonus_pct) / 100;
}

bool mission_can_accept(const mission_state& state, int index,
                        const reputation_state& reputation) {
    if (index < 0 || index >= static_cast<int>(state.entries.size())) {
        return false;
    }
    return state.entries[index].status == mission_status::available
        && !has_active_mission(state)
        && mission_unlocked(kMissions[index], reputation);
}

bool mission_accept(mission_state& state, int index,
                    const reputation_state& reputation) {
    if (!mission_can_accept(state, index, reputation)) {
        return false;
    }
    state.entries[index].status = mission_status::active;
    state.entries[index].progress = 0;
    return true;
}

void mission_on_hostile_destroyed(mission_state& state, scene_id site) {
    for (int i = 0; i < kMissionCount; i++) {
        if (i >= static_cast<int>(state.entries.size())) {
            break;
        }
        mission_entry& entry = state.entries[i];
        if (entry.status != mission_status::active) {
            continue;
        }
        const mission_def& def = kMissions[i];
        if (def.kind == mission_kind::combat && def.site == site
            && entry.progress < def.required_count) {
            entry.progress++;
        }
    }
}

bool mission_claim(mission_state& state, int index, station_storage& storage,
                   int& aurels, scene_id claim_station,
                   reputation_state& reputation) {
    if (index < 0 || index >= static_cast<int>(state.entries.size())) {
        return false;
    }
    mission_entry& entry = state.entries[index];
    if (mission_status_for(state, index, storage) != mission_status::ready) {
        return false;
    }
    const mission_def& def = kMissions[index];
    if (def.kind != mission_kind::combat && def.item_id
        && !storage.remove_cargo(
            def.site, def.item_id, def.required_count)) {
        return false;
    }
    if (def.reward_item && def.reward_item_count > 0
        && !storage.add_cargo(
            claim_station, def.reward_item, def.reward_item_count)) {
        if (def.kind != mission_kind::combat && def.item_id) {
            storage.add_cargo(def.site, def.item_id, def.required_count);
        }
        return false;
    }
    aurels += mission_reward(def, reputation);
    reputation_on_mission_claimed(reputation, def.faction);
    entry.status = mission_status::completed;
    entry.progress = 0;
    return true;
}
