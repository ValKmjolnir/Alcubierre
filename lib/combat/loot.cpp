#include "combat/loot.hpp"

#include <algorithm>

#include "combat/weapon_def.hpp"
#include "ship/ship_class.hpp"

namespace {

unsigned int hash_u32(unsigned int x) {
    x ^= x >> 16;
    x *= 0x7feb352dU;
    x ^= x >> 15;
    x *= 0x846ca68bU;
    x ^= x >> 16;
    return x;
}

float roll01(unsigned int seed, unsigned int stream) {
    const unsigned int h = hash_u32(seed + stream * 0x9e3779b9U);
    return static_cast<float>(h & 0x00ffffffU)
        / static_cast<float>(0x00ffffff);
}

int roll_range(unsigned int seed, unsigned int stream, int lo, int hi) {
    if (hi <= lo) {
        return lo;
    }
    const int span = hi - lo + 1;
    return lo + int(roll01(seed, stream) * float(span)) % span;
}

int size_index(const ship_class_def& cls) {
    switch (cls.size) {
    case ship_size::capsule: return 0;
    case ship_size::frigate: return 1;
    case ship_size::destroyer: return 2;
    case ship_size::cruiser: return 3;
    case ship_size::battlecruiser: return 4;
    case ship_size::battleship: return 5;
    case ship_size::carrier: return 6;
    case ship_size::dreadnought: return 7;
    case ship_size::supercarrier: return 8;
    case ship_size::titan: return 9;
    }
    return 1;
}

weapon_size best_slot_size(const ship_class_def& cls) {
    weapon_size best = weapon_size::small;
    for (const hardpoint_def& slot : cls.hardpoints) {
        if (weapon_size_rank(slot.size) > weapon_size_rank(best)) {
            best = slot.size;
        }
    }
    return best;
}

}

std::vector<cargo_entry> roll_wreck_salvage(const ship_class_def& cls,
                                            unsigned int seed) {
    std::vector<cargo_entry> out;
    const int tier = size_index(cls);
    if (tier <= 0) {
        return out;
    }
    const int scraps = 1 + tier * 2 + roll_range(seed, 1, 0, tier);
    const int components = tier >= 3 ? 1 + (tier - 2) / 2 : 0;
    cargo_add(out, "metal_scraps", scraps);
    if (components > 0) {
        cargo_add(out, "damaged_components", components);
    }
    return out;
}

std::vector<cargo_entry> roll_container_loot(bool data_container,
                                             unsigned int seed) {
    std::vector<cargo_entry> out;
    const char* artifact =
        data_container ? "data_artifact" : "relic_artifact";
    cargo_add(out, artifact, roll_range(seed, 21, 1, 2));
    cargo_add(out, "metal_scraps", roll_range(seed, 22, 1, 3));
    if (roll01(seed, 23) < (data_container ? 0.5f : 0.25f)) {
        cargo_add(out, "damaged_components", 1);
    }
    return out;
}

std::vector<cargo_entry> roll_wreck_loot(const ship_class_def& cls,
                                         unsigned int seed) {
    std::vector<cargo_entry> out;
    const int tier = size_index(cls);
    if (tier <= 0) {
        return out;
    }

    cargo_add(out, "iron_ingot", roll_range(seed, 10, tier, tier * 2 + 1));
    if (tier >= 3) {
        cargo_add(out, "titanium_ingot",
                  roll_range(seed, 11, 1, tier - 1));
    }

    const weapon_size slot = best_slot_size(cls);
    std::vector<const weapon_def*> candidates;
    const weapon_def* weapons = weapon_catalog();
    const int weapon_count = weapon_catalog_size();
    for (int i = 0; i < weapon_count; i++) {
        if (weapon_fits(slot, weapons[i].size)) {
            candidates.push_back(&weapons[i]);
        }
    }
    if (!candidates.empty() && roll01(seed, 12) < 0.65f) {
        const size_t pick = size_t(
            roll01(seed, 13) * float(candidates.size()));
        const weapon_def* weapon = candidates[std::min(pick, candidates.size() - 1)];
        cargo_add(out, weapon->id, roll_range(seed, 14, 1, 1 + tier / 3));
    }
    if (roll01(seed, 15) < 0.20f) {
        const weapon_def* bp_weapon = candidates.empty()
            ? &weapons[0]
            : candidates[size_t(
                  roll01(seed, 16) * float(candidates.size()))
                  % candidates.size()];
        const std::string blueprint_id = std::string("bp_") + bp_weapon->id;
        cargo_add(out, blueprint_id.c_str(), 1);
    }
    return out;
}
