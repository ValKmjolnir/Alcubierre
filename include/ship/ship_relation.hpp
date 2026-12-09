#pragma once

// How a ship stands relative to the player. Only the player is friendly today;
// everything else is hostile, but the colour mapping keeps room for neutrals.
enum class ship_relation {
    hostile,
    neutral,
    friendly
};
