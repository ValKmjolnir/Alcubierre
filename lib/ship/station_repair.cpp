#include "ship/station_repair.hpp"

#include <cmath>

#include "drone/drone.hpp"

namespace {

float missing_layer(float current, float maximum) {
    return fmaxf(maximum - fmaxf(current, 0.0f), 0.0f);
}

float durability_missing(const ship_durability& current,
                         const ship_durability& maximum) {
    return missing_layer(current.shield, maximum.shield)
        + missing_layer(current.armor, maximum.armor)
        + missing_layer(current.structure, maximum.structure);
}

}

ship_durability drone_full_health(const drone_def& def,
                                  float drone_durability_mult) {
    const float mult = fmaxf(drone_durability_mult, 0.0f);
    return {
        def.shield * mult,
        def.armor * mult,
        def.structure * mult,
    };
}

int station_repair_cost(float missing_hp) {
    if (missing_hp <= 0.0f) {
        return 0;
    }
    return int(std::ceil(missing_hp * kStationRepairCostPerHp));
}

station_repair_quote station_repair_quote_for(
    const player_ship_state& ship,
    const ship_durability& ship_current,
    const ship_durability& ship_maximum,
    float drone_durability_mult) {
    station_repair_quote quote;
    quote.ship_missing = durability_missing(ship_current, ship_maximum);
    for (const player_drone_state& entry : ship.drones) {
        const drone_def* def = find_drone(entry.drone_id.c_str());
        if (!def) {
            continue;
        }
        quote.drone_count++;
        const ship_durability full =
            drone_full_health(*def, drone_durability_mult);
        const float missing =
            durability_missing(entry.health, full);
        if (missing > 0.0f) {
            quote.damaged_drones++;
            quote.drone_missing += missing;
        }
    }
    quote.cost = station_repair_cost(
        quote.ship_missing + quote.drone_missing);
    return quote;
}

void station_repair_apply(player_ship_state& ship,
                          const ship_durability& ship_maximum,
                          float drone_durability_mult) {
    if (ship.has_runtime) {
        ship.runtime.health = ship_maximum;
    }
    for (player_drone_state& entry : ship.drones) {
        const drone_def* def = find_drone(entry.drone_id.c_str());
        if (!def) {
            continue;
        }
        entry.health =
            drone_full_health(*def, drone_durability_mult);
    }
}
