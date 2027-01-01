#pragma once

#include "drone/drone.hpp"
#include "ship/player_fleet.hpp"
#include "ship/ship_class.hpp"

constexpr float kStationRepairCostPerHp = 0.1f;

struct station_repair_quote {
    float ship_missing = 0.0f;
    float drone_missing = 0.0f;
    int drone_count = 0;
    int damaged_drones = 0;
    int cost = 0;

    bool has_damage() const {
        return ship_missing > 0.0f || drone_missing > 0.0f;
    }
};

ship_durability drone_full_health(const drone_def& def,
                                  float drone_durability_mult);
int station_repair_cost(float missing_hp);
station_repair_quote station_repair_quote_for(
    const player_ship_state& ship,
    const ship_durability& ship_current,
    const ship_durability& ship_maximum,
    float drone_durability_mult);
void station_repair_apply(player_ship_state& ship,
                          const ship_durability& ship_maximum,
                          float drone_durability_mult);
