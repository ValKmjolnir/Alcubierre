#include "economy/contracts.hpp"

#include "economy/economy.hpp"
#include "ship/station_storage.hpp"

namespace {

const contract_def kContracts[] = {
    {
        "kepler_ingot_offer",
        "Surplus Iron Ingots",
        "Buy 20 iron ingots at a discount.",
        contract_kind::item_exchange,
        scene_id::station,
        scene_id::station,
        "iron_ingot",
        20,
        420,
        0,
        0,
        0.0f,
        10,
    },
    {
        "kepler_salvage_buy",
        "Salvage Buyout",
        "Sell 3 damaged components for a premium.",
        contract_kind::item_exchange,
        scene_id::station,
        scene_id::station,
        "damaged_components",
        3,
        -150,
        0,
        0,
        0.0f,
        0,
    },
    {
        "kepler_ore_haul",
        "Ore Haul to Cygnus Relay",
        "Haul 10 iron ore to CYGNUS RELAY.",
        contract_kind::courier,
        scene_id::station,
        scene_id::cygnus_relay,
        "iron_ore",
        10,
        0,
        300,
        150,
        1800.0f,
        0,
    },
    {
        "relay_probe_haul",
        "Probe Run to Kepler",
        "Haul 4 scanner probes back to KEPLER STATION.",
        contract_kind::courier,
        scene_id::cygnus_relay,
        scene_id::station,
        "probe_core",
        4,
        0,
        400,
        250,
        1800.0f,
        10,
    },
};

constexpr int kContractCount =
    static_cast<int>(sizeof(kContracts) / sizeof(kContracts[0]));

bool valid_index(const contract_state& state, int index) {
    return index >= 0 && index < kContractCount
        && index < static_cast<int>(state.entries.size());
}

}

const contract_def* contract_definitions() {
    return kContracts;
}

int contract_definition_count() {
    return kContractCount;
}

void contract_state_init(contract_state& state) {
    state.entries.assign(kContractCount, contract_entry {});
}

const contract_entry& contract_entry_for(const contract_state& state,
                                         int index) {
    static const contract_entry empty;
    if (!valid_index(state, index)) {
        return empty;
    }
    return state.entries[index];
}

bool contract_visible_at(const contract_state& state, scene_id station,
                         int index) {
    if (!valid_index(state, index)) {
        return false;
    }
    const contract_def& def = kContracts[index];
    if (def.station == station) {
        return true;
    }
    return def.kind == contract_kind::courier && def.destination == station
        && state.entries[index].status == contract_status::active;
}

bool contract_unlocked(const contract_def& def,
                       const reputation_state& reputation) {
    const faction_id faction = faction_for_station(def.station);
    return reputation_standing(reputation, faction) >= def.min_standing;
}

bool contract_can_accept(const contract_state& state,
                         const station_storage& storage, int aurels,
                         const reputation_state& reputation,
                         scene_id station, int index) {
    if (!valid_index(state, index)) {
        return false;
    }
    const contract_def& def = kContracts[index];
    const contract_entry& entry = state.entries[index];
    if (entry.status != contract_status::available || def.station != station
        || !contract_unlocked(def, reputation)
        || reputation_refuses_service(
            reputation, faction_for_station(station))) {
        return false;
    }
    if (def.kind == contract_kind::item_exchange) {
        if (def.price > 0) {
            return aurels >= def.price;
        }
        if (def.price < 0) {
            return storage.cargo_count(station, def.item_id)
                >= def.item_count;
        }
        return false;
    }
    return aurels >= def.collateral;
}

bool contract_accept(contract_state& state, station_storage& storage,
                     int& aurels, const reputation_state& reputation,
                     scene_id station, int index) {
    if (!contract_can_accept(state, storage, aurels, reputation, station,
                             index)) {
        return false;
    }
    const contract_def& def = kContracts[index];
    contract_entry& entry = state.entries[index];
    if (def.kind == contract_kind::item_exchange) {
        if (def.price > 0) {
            if (!storage.add_cargo(station, def.item_id, def.item_count)) {
                return false;
            }
            aurels -= def.price;
        } else {
            if (!storage.remove_cargo(station, def.item_id, def.item_count)) {
                return false;
            }
            aurels += -def.price;
        }
        entry.status = contract_status::completed;
        entry.remaining = kContractRestockSeconds;
        return true;
    }
    if (!storage.add_cargo(station, def.item_id, def.item_count)) {
        return false;
    }
    aurels -= def.collateral;
    entry.status = contract_status::active;
    entry.remaining = def.deadline;
    return true;
}

bool contract_can_complete(const contract_state& state,
                           const station_storage& storage,
                           const reputation_state& reputation,
                           scene_id station, int index) {
    if (!valid_index(state, index)) {
        return false;
    }
    const contract_def& def = kContracts[index];
    const contract_entry& entry = state.entries[index];
    if (def.kind != contract_kind::courier
        || entry.status != contract_status::active
        || def.destination != station
        || reputation_refuses_service(
            reputation, faction_for_station(station))) {
        return false;
    }
    return storage.cargo_count(station, def.item_id) >= def.item_count;
}

bool contract_complete(contract_state& state, station_storage& storage,
                       int& aurels, reputation_state& reputation,
                       scene_id station, int index) {
    if (!contract_can_complete(state, storage, reputation, station, index)) {
        return false;
    }
    const contract_def& def = kContracts[index];
    contract_entry& entry = state.entries[index];
    if (!storage.remove_cargo(station, def.item_id, def.item_count)) {
        return false;
    }
    aurels += def.reward + def.collateral;
    reputation_on_contract_completed(reputation,
                                     faction_for_station(def.station));
    entry.status = contract_status::completed;
    entry.remaining = kContractRestockSeconds;
    return true;
}

bool contract_advance(contract_state& state, float dt) {
    if (dt <= 0.0f) {
        return false;
    }
    bool changed = false;
    for (contract_entry& entry : state.entries) {
        if (entry.status == contract_status::available) {
            continue;
        }
        entry.remaining -= dt;
        if (entry.remaining > 0.0f) {
            continue;
        }
        if (entry.status == contract_status::active) {
            entry.status = contract_status::completed;
            entry.remaining = kContractRestockSeconds;
        } else {
            entry.status = contract_status::available;
            entry.remaining = 0.0f;
        }
        changed = true;
    }
    return changed;
}
