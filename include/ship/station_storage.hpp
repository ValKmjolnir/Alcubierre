#pragma once

#include <vector>

#include "scenes/scene_id.hpp"
#include "ship/player_fleet.hpp"

// Station-owned storage. Each station keeps its own bin keyed by the scene
// the station lives in.
class station_storage {
public:
    bool add_cargo(scene_id station, const char* item_id, int count);
    bool remove_cargo(scene_id station, const char* item_id, int count);
    int cargo_count(scene_id station, const char* item_id) const;
    const std::vector<cargo_entry>& cargo(scene_id station) const;

private:
    struct bin {
        scene_id station;
        std::vector<cargo_entry> items;
    };

    bin* find_bin(scene_id station);
    const bin* find_bin(scene_id station) const;

    std::vector<bin> bins_;
};
