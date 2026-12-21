#include "ship/ore_def.hpp"

#include <raylib.h>

namespace {

const ore_def kOres[] = {
    { "iron_ore", "Iron Ore", ore_kind::iron },
    { "titanium_ore", "Titanium Ore", ore_kind::titanium },
};

constexpr int kOreCount = static_cast<int>(sizeof(kOres) / sizeof(kOres[0]));

}

const ore_def* ore_for(ore_kind kind) {
    for (int i = 0; i < kOreCount; i++) {
        if (kOres[i].kind == kind) {
            return &kOres[i];
        }
    }
    return &kOres[0];
}

const ore_def* find_ore(const char* id) {
    if (!id) {
        return nullptr;
    }
    for (int i = 0; i < kOreCount; i++) {
        if (TextIsEqual(kOres[i].id, id)) {
            return &kOres[i];
        }
    }
    return nullptr;
}
