#include "skills/skill.hpp"

#include <cstring>

#include "ship/ship_class.hpp"

namespace {

const skill_def kSkills[] = {
    {
        "mining", "MINING", "+5% mining yield per level",
        0.05f, 30.0f
    },
    {
        "gunnery", "GUNNERY", "+4% weapon damage per level",
        0.04f, 30.0f
    },
    {
        "capacitor_management", "CAPACITOR MANAGEMENT",
        "+5% capacitor capacity per level",
        0.05f, 30.0f
    },
    {
        "capacitor_systems_operation", "CAPACITOR SYSTEMS OPERATION",
        "+5% capacitor recharge per level",
        0.05f, 30.0f,
        { { skill_capacitor_management, 1 } }, 1
    },
    {
        "navigation", "NAVIGATION", "+5% max speed per level",
        0.05f, 30.0f
    },
    {
        "targeting", "TARGETING", "-5% lock acquisition time per level",
        -0.05f, 30.0f
    },
    {
        "astrometrics", "ASTROMETRICS", "+10% scan speed per level",
        0.10f, 30.0f
    },
    {
        "repair_systems", "REPAIR SYSTEMS",
        "+5% shield/armor repair per level",
        0.05f, 30.0f
    },
    {
        "drones", "DRONES", "+1 active drone per level",
        1.0f, 30.0f
    },
    {
        "drone_interfacing", "DRONE INTERFACING",
        "+10% drone damage per level",
        0.10f, 30.0f,
        { { skill_drones, 1 } }, 1
    },
    {
        "drone_durability", "DRONE DURABILITY",
        "+5% drone HP per level",
        0.05f, 30.0f,
        { { skill_drones, 1 } }, 1
    },
    {
        "drone_navigation", "DRONE NAVIGATION",
        "+5% drone speed per level",
        0.05f, 30.0f,
        { { skill_drones, 1 } }, 1
    },
    {
        "drone_avionics", "DRONE AVIONICS",
        "+5 km drone control range per level",
        0.25f, 30.0f,
        { { skill_drones, 1 } }, 1
    },
    {
        "light_drone_operation", "LIGHT DRONE OPERATION",
        "+5% light drone damage per level",
        0.05f, 30.0f,
        { { skill_drones, 1 } }, 1
    },
    {
        "medium_drone_operation", "MEDIUM DRONE OPERATION",
        "+5% medium drone damage per level",
        0.05f, 30.0f,
        { { skill_drones, 2 }, { skill_light_drone_operation, 1 } }, 2
    },
    {
        "heavy_drone_operation", "HEAVY DRONE OPERATION",
        "+5% heavy drone damage per level",
        0.05f, 30.0f,
        { { skill_drones, 3 }, { skill_medium_drone_operation, 1 } }, 2
    },
    {
        "mining_drone_operation", "MINING DRONE OPERATION",
        "+5% mining drone yield per level",
        0.05f, 30.0f,
        { { skill_drones, 1 } }, 1
    },
    {
        "frigate_piloting", "FRIGATE PILOTING",
        "+2% frigate max speed per level",
        0.02f, 30.0f
    },
    {
        "destroyer_piloting", "DESTROYER PILOTING",
        "+2% destroyer weapon damage per level",
        0.02f, 30.0f,
        { { skill_frigate_piloting, 1 } }, 1
    },
    {
        "cruiser_piloting", "CRUISER PILOTING",
        "+2% cruiser capacitor recharge per level",
        0.02f, 30.0f,
        { { skill_destroyer_piloting, 1 } }, 1
    },
    {
        "battlecruiser_piloting", "BATTLECRUISER PILOTING",
        "+2% battlecruiser weapon damage per level",
        0.02f, 30.0f,
        { { skill_cruiser_piloting, 1 } }, 1
    },
    {
        "battleship_piloting", "BATTLESHIP PILOTING",
        "+2% battleship capacitor capacity per level",
        0.02f, 30.0f,
        { { skill_battlecruiser_piloting, 1 } }, 1
    },
    {
        "carrier_piloting", "CARRIER PILOTING",
        "+2% carrier drone damage per level",
        0.02f, 30.0f,
        { { skill_battleship_piloting, 1 } }, 1
    },
    {
        "dreadnought_piloting", "DREADNOUGHT PILOTING",
        "+2% dreadnought weapon damage per level",
        0.02f, 30.0f,
        { { skill_battleship_piloting, 1 } }, 1
    },
    {
        "supercarrier_piloting", "SUPERCARRIER PILOTING",
        "+2% supercarrier drone HP per level",
        0.02f, 30.0f,
        { { skill_carrier_piloting, 1 } }, 1
    },
    {
        "titan_piloting", "TITAN PILOTING",
        "+2% titan weapon damage per level",
        0.02f, 30.0f,
        { { skill_supercarrier_piloting, 1 } }, 1
    },
};

constexpr int kSkillCount = int(sizeof(kSkills) / sizeof(kSkills[0]));

}

const skill_def* skill_definitions() {
    return kSkills;
}

int skill_definition_count() {
    return kSkillCount;
}

skill_series skill_series_for(int index) {
    if (index >= skill_drones && index <= skill_mining_drone_operation) {
        return skill_series::drones;
    }
    if (index >= skill_frigate_piloting && index <= skill_titan_piloting) {
        return skill_series::piloting;
    }
    return skill_series::general;
}

int skill_index_for_id(const char* id) {
    if (!id) {
        return -1;
    }
    for (int i = 0; i < kSkillCount; i++) {
        if (std::strcmp(kSkills[i].id, id) == 0) {
            return i;
        }
    }
    return -1;
}

void skill_state_init(skill_state& state) {
    state.skills.assign(static_cast<size_t>(kSkillCount), skill_progress {});
    state.active_skill = -1;
    state.queue.clear();
}

int skill_level(const skill_state& state, int index) {
    if (index < 0 || index >= int(state.skills.size())) {
        return 0;
    }
    return state.skills[static_cast<size_t>(index)].level;
}

float skill_seconds_to_next(const skill_state& state, int index) {
    if (index < 0 || index >= int(state.skills.size())) {
        return 0.0f;
    }
    const int level = state.skills[static_cast<size_t>(index)].level;
    if (level >= kSkillMaxLevel || index >= kSkillCount) {
        return 0.0f;
    }
    return kSkills[index].base_seconds * float(level + 1);
}

float skill_progress_fraction(const skill_state& state, int index) {
    if (index < 0 || index >= int(state.skills.size())) {
        return 0.0f;
    }
    const skill_progress& progress = state.skills[static_cast<size_t>(index)];
    if (progress.level >= kSkillMaxLevel) {
        return 1.0f;
    }
    const float needed = skill_seconds_to_next(state, index);
    if (needed <= 0.0f) {
        return 0.0f;
    }
    const float fraction = progress.elapsed / needed;
    if (fraction < 0.0f) {
        return 0.0f;
    }
    if (fraction > 1.0f) {
        return 1.0f;
    }
    return fraction;
}

int skill_active(const skill_state& state) {
    return state.active_skill;
}

bool skill_prerequisites_met(const skill_state& state, int index) {
    if (index < 0 || index >= kSkillCount) {
        return false;
    }
    const skill_def& def = kSkills[index];
    for (int i = 0; i < def.prereq_count; i++) {
        const skill_prerequisite& req = def.prereqs[i];
        if (skill_level(state, req.skill) < req.level) {
            return false;
        }
    }
    return true;
}

bool skill_can_train(const skill_state& state, int index) {
    if (index < 0 || index >= int(state.skills.size())
        || index >= kSkillCount) {
        return false;
    }
    if (state.skills[static_cast<size_t>(index)].level >= kSkillMaxLevel) {
        return false;
    }
    return skill_prerequisites_met(state, index);
}

bool skill_start_training(skill_state& state, int index) {
    if (!skill_can_train(state, index)) {
        return false;
    }
    for (auto it = state.queue.begin(); it != state.queue.end();) {
        if (*it == index) {
            it = state.queue.erase(it);
        } else {
            ++it;
        }
    }
    state.active_skill = index;
    return true;
}

bool skill_is_queued(const skill_state& state, int index) {
    return skill_queue_position(state, index) > 0;
}

int skill_queued_levels(const skill_state& state, int index) {
    int count = 0;
    for (int queued : state.queue) {
        if (queued == index) {
            count++;
        }
    }
    return count;
}

int skill_queue_position(const skill_state& state, int index) {
    for (size_t i = 0; i < state.queue.size(); i++) {
        if (state.queue[i] == index) {
            return int(i) + 1;
        }
    }
    return 0;
}

int skill_queue_size(const skill_state& state) {
    return int(state.queue.size());
}

bool skill_can_queue_more(const skill_state& state, int index) {
    if (index < 0 || index >= int(state.skills.size())
        || index >= kSkillCount) {
        return false;
    }
    if (!skill_prerequisites_met(state, index)) {
        return false;
    }
    const int pending = skill_level(state, index)
        + (state.active_skill == index ? 1 : 0)
        + skill_queued_levels(state, index);
    return pending < kSkillMaxLevel;
}

int skill_next_queued_level(const skill_state& state, int index) {
    if (!skill_can_queue_more(state, index)) {
        return 0;
    }
    return skill_level(state, index)
        + (state.active_skill == index ? 1 : 0)
        + skill_queued_levels(state, index) + 1;
}

bool skill_queue_add(skill_state& state, int index) {
    if (!skill_can_queue_more(state, index)) {
        return false;
    }
    if (state.active_skill < 0) {
        return skill_start_training(state, index);
    }
    if (int(state.queue.size()) >= kSkillMaxQueue) {
        return false;
    }
    state.queue.push_back(index);
    return true;
}

bool skill_queue_remove(skill_state& state, int index) {
    for (size_t i = state.queue.size(); i > 0; --i) {
        if (state.queue[i - 1] == index) {
            state.queue.erase(
                state.queue.begin() + static_cast<std::ptrdiff_t>(i - 1));
            return true;
        }
    }
    return false;
}

bool skill_update(skill_state& state, float dt) {
    if (dt <= 0.0f) {
        return false;
    }
    auto promote_next = [&state]() {
        while (!state.queue.empty()) {
            const int next = state.queue.front();
            state.queue.erase(state.queue.begin());
            if (next >= 0 && next < int(state.skills.size())
                && next < kSkillCount
                && state.skills[static_cast<size_t>(next)].level < kSkillMaxLevel
                && skill_prerequisites_met(state, next)) {
                state.active_skill = next;
                return true;
            }
        }
        state.active_skill = -1;
        return false;
    };

    if (state.active_skill < 0 || state.active_skill >= int(state.skills.size())
        || state.active_skill >= kSkillCount) {
        if (!promote_next()) {
            state.active_skill = -1;
            return false;
        }
    }

    bool leveled = false;
    float remaining = dt;
    int guard = 0;
    while (remaining > 0.0f && guard++ < 4096) {
        const int index = state.active_skill;
        if (index < 0 || index >= int(state.skills.size())
            || index >= kSkillCount) {
            break;
        }
        const skill_def& def = kSkills[index];
        if (def.base_seconds <= 0.0f) {
            break;
        }
        skill_progress& progress = state.skills[static_cast<size_t>(index)];
        if (progress.level >= kSkillMaxLevel) {
            progress.level = kSkillMaxLevel;
            progress.elapsed = 0.0f;
            if (!promote_next()) {
                break;
            }
            continue;
        }
        const float needed = def.base_seconds * float(progress.level + 1);
        const float total = progress.elapsed + remaining;
        if (total < needed - 1e-5f) {
            progress.elapsed = total;
            break;
        }
        remaining = total - needed;
        progress.elapsed = 0.0f;
        progress.level++;
        leveled = true;
        state.active_skill = -1;
        if (!promote_next()) {
            break;
        }
        if (remaining <= 1e-5f) {
            break;
        }
    }
    return leveled;
}

skill_bonuses skill_bonuses_for(const skill_state& state) {
    skill_bonuses bonuses;
    for (int i = 0; i < kSkillCount; i++) {
        const int level = skill_level(state, i);
        if (level <= 0) {
            continue;
        }
        const float value = kSkills[i].bonus_per_level * float(level);
        switch (static_cast<skill_id>(i)) {
        case skill_mining:
            bonuses.mining_yield_mult = 1.0f + value;
            break;
        case skill_gunnery:
            bonuses.weapon_damage_mult = 1.0f + value;
            break;
        case skill_capacitor_management:
            bonuses.capacitor_capacity_mult = 1.0f + value;
            break;
        case skill_capacitor_systems_operation:
            bonuses.capacitor_recharge_mult = 1.0f + value;
            break;
        case skill_navigation:
            bonuses.max_speed_mult = 1.0f + value;
            break;
        case skill_targeting:
            bonuses.lock_time_mult = 1.0f + value;
            break;
        case skill_astrometrics:
            bonuses.scan_speed_mult = 1.0f + value;
            break;
        case skill_repair_systems:
            bonuses.repair_mult = 1.0f + value;
            break;
        case skill_drones:
            bonuses.max_active_drones = level;
            break;
        case skill_drone_interfacing:
            bonuses.drone_damage_mult = 1.0f + value;
            bonuses.mining_drone_yield_mult *= 1.0f + value;
            break;
        case skill_drone_durability:
            bonuses.drone_durability_mult = 1.0f + value;
            break;
        case skill_drone_navigation:
            bonuses.drone_speed_mult = 1.0f + value;
            break;
        case skill_drone_avionics:
            bonuses.drone_control_range_mult = 1.0f + value;
            break;
        case skill_light_drone_operation:
            bonuses.light_drone_damage_mult = 1.0f + value;
            break;
        case skill_medium_drone_operation:
            bonuses.medium_drone_damage_mult = 1.0f + value;
            break;
        case skill_heavy_drone_operation:
            bonuses.heavy_drone_damage_mult = 1.0f + value;
            break;
        case skill_mining_drone_operation:
            bonuses.mining_drone_yield_mult *= 1.0f + value;
            break;
        case skill_frigate_piloting:
        case skill_destroyer_piloting:
        case skill_cruiser_piloting:
        case skill_battlecruiser_piloting:
        case skill_battleship_piloting:
        case skill_carrier_piloting:
        case skill_dreadnought_piloting:
        case skill_supercarrier_piloting:
        case skill_titan_piloting:
            // Applied per active ship size by apply_piloting_bonuses().
            break;
        case skill_count:
            break;
        }
    }
    return bonuses;
}

int ship_piloting_skill_for_size(ship_size size) {
    switch (size) {
    case ship_size::frigate: return skill_frigate_piloting;
    case ship_size::destroyer: return skill_destroyer_piloting;
    case ship_size::cruiser: return skill_cruiser_piloting;
    case ship_size::battlecruiser: return skill_battlecruiser_piloting;
    case ship_size::battleship: return skill_battleship_piloting;
    case ship_size::carrier: return skill_carrier_piloting;
    case ship_size::dreadnought: return skill_dreadnought_piloting;
    case ship_size::supercarrier: return skill_supercarrier_piloting;
    case ship_size::titan: return skill_titan_piloting;
    case ship_size::capsule: return -1;
    }
    return -1;
}

bool ship_class_requires_piloting(const ship_class_def& cls) {
    if (cls.id && std::strcmp(cls.id, "corvette_glb") == 0) {
        return false;
    }
    return ship_piloting_skill_for_size(cls.size) >= 0;
}

bool ship_can_be_piloted(const skill_state& state,
                         const ship_class_def& cls) {
    if (!ship_class_requires_piloting(cls)) {
        return true;
    }
    const int index = ship_piloting_skill_for_size(cls.size);
    return index >= 0 && skill_level(state, index) >= 1;
}

void apply_piloting_bonuses(skill_bonuses& bonuses, const skill_state& state,
                            const ship_class_def& cls) {
    const int index = ship_piloting_skill_for_size(cls.size);
    if (index < 0) {
        return;
    }
    const int level = skill_level(state, index);
    if (level <= 0) {
        return;
    }
    const float mult = 1.0f
        + kSkills[index].bonus_per_level * float(level);
    switch (cls.size) {
    case ship_size::frigate:
        bonuses.max_speed_mult *= mult;
        break;
    case ship_size::destroyer:
    case ship_size::battlecruiser:
    case ship_size::dreadnought:
    case ship_size::titan:
        bonuses.weapon_damage_mult *= mult;
        break;
    case ship_size::cruiser:
        bonuses.capacitor_recharge_mult *= mult;
        break;
    case ship_size::battleship:
        bonuses.capacitor_capacity_mult *= mult;
        break;
    case ship_size::carrier:
        bonuses.drone_damage_mult *= mult;
        break;
    case ship_size::supercarrier:
        bonuses.drone_durability_mult *= mult;
        break;
    case ship_size::capsule:
        break;
    }
}
