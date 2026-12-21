#pragma once

enum class ore_kind {
    iron,
    titanium
};

struct ore_def {
    const char* id;
    const char* name;
    ore_kind kind;
};

const ore_def* ore_for(ore_kind kind);
const ore_def* find_ore(const char* id);
