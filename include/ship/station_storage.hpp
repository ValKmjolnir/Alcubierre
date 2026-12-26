#pragma once

#include <vector>

#include "scenes/scene_id.hpp"
#include "ship/player_fleet.hpp"

struct station_storage_entry {
    scene_id station = scene_id::station;
    std::vector<cargo_entry> items;
};

// Station-owned storage. Each station keeps its own bin keyed by the scene
// the station lives in.
class station_storage {
public:
    bool add_cargo(scene_id station, const char* item_id, int count);
    bool remove_cargo(scene_id station, const char* item_id, int count);
    int cargo_count(scene_id station, const char* item_id) const;
    const std::vector<cargo_entry>& cargo(scene_id station) const;
    bool transfer_from_ship(scene_id station, player_ship_state& ship,
                            const char* item_id, int count);
    bool transfer_to_ship(scene_id station, player_ship_state& ship,
                          const char* item_id, int count);
    bool transfer_drones_to_bay(scene_id station, player_fleet& fleet,
                               const char* drone_id, int count);
    bool transfer_drones_from_bay(scene_id station, player_fleet& fleet,
                                  const char* drone_id, int count);
    std::vector<station_storage_entry> entries() const;
    void replace_entries(const std::vector<station_storage_entry>& entries);

private:
    struct bin {
        scene_id station;
        std::vector<cargo_entry> items;
    };

    bin* find_bin(scene_id station);
    const bin* find_bin(scene_id station) const;

    std::vector<bin> bins_;
};
