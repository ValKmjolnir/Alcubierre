#pragma once

#include <vector>

#include "ship/player_fleet.hpp"

struct ship_class_def;

// Deterministic loot and salvage yields for a destroyed ship. The same seed
// reproduces the same wreck contents, which lets tests assert drops without
// relying on global RNG state.
std::vector<cargo_entry> roll_wreck_loot(const ship_class_def& cls,
                                         unsigned int seed);
std::vector<cargo_entry> roll_wreck_salvage(const ship_class_def& cls,
                                            unsigned int seed);
