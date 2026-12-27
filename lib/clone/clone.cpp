#include "clone/clone.hpp"

#include "ship/station_storage.hpp"

namespace {

const implant_def kImplants[] = {
    {
        "weapon_implant_1", "Weapon Amplifier I",
        "+5% weapon damage.", implant_slot::weapon, 1, 0.05f, 500, 300,
    },
    {
        "weapon_implant_2", "Weapon Amplifier II",
        "+10% weapon damage.", implant_slot::weapon, 2, 0.10f, 1500, 900,
    },
    {
        "weapon_implant_3", "Weapon Amplifier III",
        "+15% weapon damage.", implant_slot::weapon, 3, 0.15f, 4000, 2400,
    },
    {
        "mining_implant_1", "Mining Optimizer I",
        "+5% mining yield.", implant_slot::mining, 1, 0.05f, 500, 300,
    },
    {
        "mining_implant_2", "Mining Optimizer II",
        "+10% mining yield.", implant_slot::mining, 2, 0.10f, 1500, 900,
    },
    {
        "mining_implant_3", "Mining Optimizer III",
        "+15% mining yield.", implant_slot::mining, 3, 0.15f, 4000, 2400,
    },
    {
        "defense_implant_1", "Repair Matrix I",
        "+5% shield and armor repair.", implant_slot::defense, 1, 0.05f,
        500, 300,
    },
    {
        "defense_implant_2", "Repair Matrix II",
        "+10% shield and armor repair.", implant_slot::defense, 2, 0.10f,
        1500, 900,
    },
    {
        "defense_implant_3", "Repair Matrix III",
        "+15% shield and armor repair.", implant_slot::defense, 3, 0.15f,
        4000, 2400,
    },
    {
        "capacitor_implant_1", "Capacitor Cell I",
        "+5% capacitor capacity.", implant_slot::capacitor, 1, 0.05f,
        500, 300,
    },
    {
        "capacitor_implant_2", "Capacitor Cell II",
        "+10% capacitor capacity.", implant_slot::capacitor, 2, 0.10f,
        1500, 900,
    },
    {
        "capacitor_implant_3", "Capacitor Cell III",
        "+15% capacitor capacity.", implant_slot::capacitor, 3, 0.15f,
        4000, 2400,
    },
    {
        "neural_implant_1", "Neural Accelerator I",
        "+5% skill training speed.", implant_slot::neural, 1, 0.05f,
        500, 300,
    },
    {
        "neural_implant_2", "Neural Accelerator II",
        "+10% skill training speed.", implant_slot::neural, 2, 0.10f,
        1500, 900,
    },
    {
        "neural_implant_3", "Neural Accelerator III",
        "+15% skill training speed.", implant_slot::neural, 3, 0.15f,
        4000, 2400,
    },
};

constexpr int kImplantCount =
    static_cast<int>(sizeof(kImplants) / sizeof(kImplants[0]));

bool slot_valid(implant_slot slot) {
    const int index = static_cast<int>(slot);
    return index >= 0 && index < kImplantSlotCount;
}

}

const implant_def* implant_definitions() {
    return kImplants;
}

int implant_definition_count() {
    return kImplantCount;
}

const implant_def* find_implant(const char* id) {
    if (!id) {
        return nullptr;
    }
    for (int i = 0; i < kImplantCount; i++) {
        if (TextIsEqual(kImplants[i].id, id)) {
            return &kImplants[i];
        }
    }
    return nullptr;
}

const char* implant_slot_name(implant_slot slot) {
    switch (slot) {
    case implant_slot::weapon: return "WEAPON";
    case implant_slot::mining: return "MINING";
    case implant_slot::defense: return "DEFENSE";
    case implant_slot::capacitor: return "CAPACITOR";
    case implant_slot::neural: return "NEURAL";
    }
    return "--";
}

const char* implant_bonus_label(implant_slot slot) {
    switch (slot) {
    case implant_slot::weapon: return "WEAPON DAMAGE";
    case implant_slot::mining: return "MINING YIELD";
    case implant_slot::defense: return "REPAIR AMOUNT";
    case implant_slot::capacitor: return "CAPACITOR CAPACITY";
    case implant_slot::neural: return "TRAINING SPEED";
    }
    return "BONUS";
}

bool clone_station_valid(scene_id station) {
    return station == scene_id::station || station == scene_id::cygnus_relay;
}

void clone_state_init(clone_state& state) {
    state.home_station = scene_id::station;
    for (int i = 0; i < kImplantSlotCount; i++) {
        state.implants[i] = nullptr;
    }
}

const char* clone_implant_in_slot(const clone_state& state,
                                  implant_slot slot) {
    if (!slot_valid(slot)) {
        return nullptr;
    }
    return state.implants[static_cast<int>(slot)];
}

const implant_def* clone_implant_def(const clone_state& state,
                                     implant_slot slot) {
    return find_implant(clone_implant_in_slot(state, slot));
}

bool clone_can_install(const clone_state& state,
                       const station_storage& storage, scene_id station,
                       const char* implant_id) {
    const implant_def* def = find_implant(implant_id);
    if (!def || !slot_valid(def->slot)) {
        return false;
    }
    const int index = static_cast<int>(def->slot);
    if (state.implants[index] != nullptr) {
        return false;
    }
    return storage.cargo_count(station, def->id) > 0;
}

bool clone_install(clone_state& state, station_storage& storage,
                   scene_id station, const char* implant_id) {
    if (!clone_can_install(state, storage, station, implant_id)) {
        return false;
    }
    const implant_def* def = find_implant(implant_id);
    if (!storage.remove_cargo(station, def->id, 1)) {
        return false;
    }
    state.implants[static_cast<int>(def->slot)] = def->id;
    return true;
}

bool clone_can_remove(const clone_state& state, implant_slot slot) {
    return slot_valid(slot)
        && state.implants[static_cast<int>(slot)] != nullptr;
}

bool clone_remove(clone_state& state, station_storage& storage,
                  scene_id station, implant_slot slot) {
    if (!clone_can_remove(state, slot)) {
        return false;
    }
    const int index = static_cast<int>(slot);
    const char* implant_id = state.implants[index];
    if (!storage.add_cargo(station, implant_id, 1)) {
        return false;
    }
    state.implants[index] = nullptr;
    return true;
}

void clone_clear_implants(clone_state& state) {
    for (int i = 0; i < kImplantSlotCount; i++) {
        state.implants[i] = nullptr;
    }
}

bool clone_can_update_home(const clone_state& state, int aurels,
                           scene_id station) {
    return clone_station_valid(station) && state.home_station != station
        && aurels >= kCloneUpdateCost;
}

bool clone_update_home(clone_state& state, int& aurels, scene_id station) {
    if (!clone_can_update_home(state, aurels, station)) {
        return false;
    }
    aurels -= kCloneUpdateCost;
    state.home_station = station;
    return true;
}

implant_bonuses implant_bonuses_for(const clone_state& state) {
    implant_bonuses bonuses;
    for (int i = 0; i < kImplantSlotCount; i++) {
        const implant_def* def = find_implant(state.implants[i]);
        if (!def) {
            continue;
        }
        const float mult = 1.0f + def->bonus;
        switch (def->slot) {
        case implant_slot::weapon:
            bonuses.weapon_damage_mult *= mult;
            break;
        case implant_slot::mining:
            bonuses.mining_yield_mult *= mult;
            break;
        case implant_slot::defense:
            bonuses.repair_mult *= mult;
            break;
        case implant_slot::capacitor:
            bonuses.capacitor_capacity_mult *= mult;
            break;
        case implant_slot::neural:
            bonuses.training_speed_mult *= mult;
            break;
        }
    }
    return bonuses;
}

void apply_implant_bonuses(const clone_state& state, skill_bonuses& bonuses) {
    const implant_bonuses implants = implant_bonuses_for(state);
    bonuses.weapon_damage_mult *= implants.weapon_damage_mult;
    bonuses.mining_yield_mult *= implants.mining_yield_mult;
    bonuses.repair_mult *= implants.repair_mult;
    bonuses.capacitor_capacity_mult *= implants.capacitor_capacity_mult;
    bonuses.training_speed_mult *= implants.training_speed_mult;
}
