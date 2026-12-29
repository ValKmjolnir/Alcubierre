#pragma once

#include "scenes/scene_id.hpp"
#include "ship/ship_relation.hpp"

class ship;
class targetable;

enum class faction_id : int {
    none = -1,
    verge = 0,
    cygnus = 1,
    marauders = 2
};

constexpr int kFactionCount = 3;
constexpr int kReputationMin = -100;
constexpr int kReputationMax = 100;
constexpr int kReputationHostileThreshold = -50;
constexpr int kReputationServiceMin = -50;
constexpr int kReputationFriendlyThreshold = 50;

struct faction_def {
    faction_id id;
    const char* name;
    const char* short_name;
};

int faction_count();
const faction_def* faction_definitions();
const faction_def* faction_definition(faction_id id);
const char* faction_name(faction_id id);
const char* faction_short_name(faction_id id);

faction_id faction_for_station(scene_id station);
faction_id faction_for_site(scene_id site);

struct reputation_state {
    int standing[kFactionCount] = { 0, 0, 0 };
};

void reputation_state_init(reputation_state& state);
bool faction_valid(faction_id id);
int reputation_standing(const reputation_state& state, faction_id id);
bool reputation_add(reputation_state& state, faction_id id, int delta);
bool reputation_is_hostile(const reputation_state& state, faction_id id);
bool reputation_is_friendly(const reputation_state& state, faction_id id);
bool reputation_refuses_service(const reputation_state& state, faction_id id);

ship_relation reputation_ship_relation(const reputation_state& state,
                                       faction_id id, ship_relation base);

int reputation_broker_fee_permille(const reputation_state& state,
                                   scene_id station);
int reputation_sales_tax_permille(const reputation_state& state,
                                  scene_id station);
int reputation_broker_fee_permille_for(const reputation_state& state,
                                       faction_id id);
int reputation_sales_tax_permille_for(const reputation_state& state,
                                      faction_id id);

void reputation_on_ship_destroyed(reputation_state& state, faction_id victim);
bool reputation_on_player_kill(reputation_state& state, faction_id victim,
                               const targetable* attacker, const ship* player);
void reputation_on_mission_claimed(reputation_state& state, faction_id faction);
void reputation_on_contract_completed(reputation_state& state,
                                      faction_id faction);
