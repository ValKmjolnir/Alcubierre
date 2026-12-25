#include "skills/skill.hpp"

#include <cstring>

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
        0.05f, 30.0f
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
        0.10f, 30.0f
    },
    {
        "drone_durability", "DRONE DURABILITY",
        "+5% drone HP per level",
        0.05f, 30.0f
    },
    {
        "drone_navigation", "DRONE NAVIGATION",
        "+5% drone speed per level",
        0.05f, 30.0f
    },
    {
        "drone_avionics", "DRONE AVIONICS",
        "+5 km drone control range per level",
        0.25f, 30.0f
    },
    {
        "light_drone_operation", "LIGHT DRONE OPERATION",
        "+5% light drone damage per level",
        0.05f, 30.0f
    },
    {
        "medium_drone_operation", "MEDIUM DRONE OPERATION",
        "+5% medium drone damage per level",
        0.05f, 30.0f
    },
    {
        "heavy_drone_operation", "HEAVY DRONE OPERATION",
        "+5% heavy drone damage per level",
        0.05f, 30.0f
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

bool skill_start_training(skill_state& state, int index) {
    if (index < 0 || index >= int(state.skills.size())) {
        return false;
    }
    if (state.skills[static_cast<size_t>(index)].level >= kSkillMaxLevel) {
        return false;
    }
    state.active_skill = index;
    return true;
}

bool skill_update(skill_state& state, float dt) {
    if (dt <= 0.0f) {
        return false;
    }
    const int index = state.active_skill;
    if (index < 0 || index >= int(state.skills.size()) || index >= kSkillCount) {
        return false;
    }
    const skill_def& def = kSkills[index];
    if (def.base_seconds <= 0.0f) {
        return false;
    }

    skill_progress& progress = state.skills[static_cast<size_t>(index)];
    if (progress.level >= kSkillMaxLevel) {
        state.active_skill = -1;
        progress.elapsed = 0.0f;
        return false;
    }

    bool leveled = false;
    float remaining = dt;
    while (remaining > 0.0f) {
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
        if (progress.level >= kSkillMaxLevel) {
            progress.level = kSkillMaxLevel;
            progress.elapsed = 0.0f;
            state.active_skill = -1;
            break;
        }
        if (remaining <= 1e-5f) {
            remaining = 0.0f;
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
        case skill_count:
            break;
        }
    }
    return bonuses;
}
