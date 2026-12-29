#include "reputation/reputation.hpp"

#include <algorithm>

#include "combat/targetable.hpp"
#include "object/drone.hpp"
#include "ship/ship.hpp"

namespace {

constexpr int kBaseBrokerFeePermille = 30;
constexpr int kBaseSalesTaxPermille = 20;
constexpr int kKillVictimDelta = -5;
constexpr int kKillEnemyDelta = 1;
constexpr int kMissionClaimDelta = 10;
constexpr int kContractCompleteDelta = 3;

const faction_def kFactions[kFactionCount] = {
    { faction_id::verge, "VERGE COMPACT", "VERGE" },
    { faction_id::cygnus, "CYGNUS SYNDICATE", "CYGNUS" },
    { faction_id::marauders, "MARAUDERS", "MARAUDERS" },
};

}

int faction_count() {
    return kFactionCount;
}

const faction_def* faction_definitions() {
    return kFactions;
}

const faction_def* faction_definition(faction_id id) {
    const int index = static_cast<int>(id);
    if (index < 0 || index >= kFactionCount) {
        return nullptr;
    }
    return &kFactions[index];
}

const char* faction_name(faction_id id) {
    const faction_def* def = faction_definition(id);
    return def ? def->name : "--";
}

const char* faction_short_name(faction_id id) {
    const faction_def* def = faction_definition(id);
    return def ? def->short_name : "--";
}

faction_id faction_for_station(scene_id station) {
    switch (station) {
    case scene_id::station:
    case scene_id::station_interior:
        return faction_id::verge;
    case scene_id::cygnus_relay:
        return faction_id::cygnus;
    default:
        return faction_for_site(station);
    }
}

faction_id faction_for_site(scene_id site) {
    switch (site) {
    case scene_id::cygnus_gate:
    case scene_id::cygnus_relay:
    case scene_id::cygnus_shoal:
    case scene_id::cygnus_periapsis:
    case scene_id::cygnus_picket:
    case scene_id::cygnus_data:
    case scene_id::cygnus_combat:
    case scene_id::cygnus_cache:
        return faction_id::cygnus;
    default:
        return faction_id::verge;
    }
}

void reputation_state_init(reputation_state& state) {
    for (int i = 0; i < kFactionCount; i++) {
        state.standing[i] = 0;
    }
}

bool faction_valid(faction_id id) {
    const int index = static_cast<int>(id);
    return index >= 0 && index < kFactionCount;
}

int reputation_standing(const reputation_state& state, faction_id id) {
    if (!faction_valid(id)) {
        return 0;
    }
    return state.standing[static_cast<int>(id)];
}

bool reputation_add(reputation_state& state, faction_id id, int delta) {
    if (!faction_valid(id) || delta == 0) {
        return false;
    }
    int& standing = state.standing[static_cast<int>(id)];
    const int next = std::clamp(standing + delta,
                                kReputationMin, kReputationMax);
    if (next == standing) {
        return false;
    }
    standing = next;
    return true;
}

bool reputation_is_hostile(const reputation_state& state, faction_id id) {
    return faction_valid(id)
        && reputation_standing(state, id) <= kReputationHostileThreshold;
}

bool reputation_is_friendly(const reputation_state& state, faction_id id) {
    return faction_valid(id)
        && reputation_standing(state, id) >= kReputationFriendlyThreshold;
}

bool reputation_refuses_service(const reputation_state& state,
                                faction_id id) {
    return faction_valid(id)
        && reputation_standing(state, id) <= kReputationServiceMin;
}

ship_relation reputation_ship_relation(const reputation_state& state,
                                       faction_id id, ship_relation base) {
    if (!faction_valid(id)) {
        return base;
    }
    if (reputation_is_hostile(state, id)) {
        return ship_relation::hostile;
    }
    if (reputation_is_friendly(state, id)) {
        return ship_relation::friendly;
    }
    return base;
}

int reputation_broker_fee_permille_for(const reputation_state& state,
                                       faction_id id) {
    if (!faction_valid(id)) {
        return kBaseBrokerFeePermille;
    }
    const int value =
        kBaseBrokerFeePermille - state.standing[static_cast<int>(id)] / 5;
    return std::clamp(value, 10, 50);
}

int reputation_sales_tax_permille_for(const reputation_state& state,
                                      faction_id id) {
    if (!faction_valid(id)) {
        return kBaseSalesTaxPermille;
    }
    const int value =
        kBaseSalesTaxPermille - state.standing[static_cast<int>(id)] / 10;
    return std::clamp(value, 10, 30);
}

int reputation_broker_fee_permille(const reputation_state& state,
                                   scene_id station) {
    return reputation_broker_fee_permille_for(
        state, faction_for_station(station));
}

int reputation_sales_tax_permille(const reputation_state& state,
                                  scene_id station) {
    return reputation_sales_tax_permille_for(
        state, faction_for_station(station));
}

void reputation_on_ship_destroyed(reputation_state& state, faction_id victim) {
    if (!faction_valid(victim)) {
        return;
    }
    reputation_add(state, victim, kKillVictimDelta);
    switch (victim) {
    case faction_id::marauders:
        reputation_add(state, faction_id::verge, kKillEnemyDelta);
        reputation_add(state, faction_id::cygnus, kKillEnemyDelta);
        break;
    case faction_id::verge:
    case faction_id::cygnus:
        reputation_add(state, faction_id::marauders, kKillEnemyDelta);
        break;
    default:
        break;
    }
}

bool reputation_on_player_kill(reputation_state& state, faction_id victim,
                               const targetable* attacker, const ship* player) {
    if (!faction_valid(victim) || !attacker || !player) {
        return false;
    }
    const bool player_attacker = attacker == player
        || (attacker->kind() == target_kind::drone
            && static_cast<const drone*>(attacker)->owner() == player);
    if (!player_attacker) {
        return false;
    }
    const reputation_state before = state;
    reputation_on_ship_destroyed(state, victim);
    for (int i = 0; i < kFactionCount; i++) {
        if (state.standing[i] != before.standing[i]) {
            return true;
        }
    }
    return false;
}

void reputation_on_mission_claimed(reputation_state& state,
                                   faction_id faction) {
    reputation_add(state, faction, kMissionClaimDelta);
}

void reputation_on_contract_completed(reputation_state& state,
                                      faction_id faction) {
    reputation_add(state, faction, kContractCompleteDelta);
}
