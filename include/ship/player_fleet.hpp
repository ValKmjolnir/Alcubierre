#pragma once

#include <string>
#include <vector>

#include "scenes/scene_id.hpp"
#include "ship/ship_class.hpp"

struct cargo_entry {
    std::string item_id;
    int count = 0;
};

struct player_drone_state {
    std::string drone_id;
    ship_durability health {};
};

// Persistent state of one ship owned by the player. `weapons` is indexed by
// hardpoint slot; an empty string leaves that slot unfitted. `cargo` is this
// ship's own hold; `drones` are the units stowed in the drone bay. `station`
// is the station where the ship is parked; it can only be switched between
// while docked at that station.
struct player_ship_state {
    std::string class_id;
    std::vector<std::string> weapons;
    std::vector<cargo_entry> cargo;
    std::vector<player_drone_state> drones;
    ship_runtime_state runtime;
    bool has_runtime = false;
    scene_id station = scene_id::station;
};

bool ship_station_valid(scene_id station);

int player_fleet_drone_count(const player_ship_state& state,
                             const char* drone_id);
float player_fleet_drone_bay_used(const player_ship_state& state);
float player_fleet_drone_bay_capacity(const player_ship_state& state);
bool player_fleet_can_add_drone(const player_ship_state& state,
                                const char* drone_id);
bool player_fleet_add_drone(player_ship_state& state, const char* drone_id);
bool player_fleet_remove_drone(player_ship_state& state,
                               const char* drone_id);

bool cargo_add(std::vector<cargo_entry>& items, const char* item_id,
               int count);
bool cargo_remove(std::vector<cargo_entry>& items, const char* item_id,
                  int count);
int cargo_count(const std::vector<cargo_entry>& items, const char* item_id);

bool player_fleet_add_cargo(player_ship_state& state, const char* item_id,
                            int count);
bool player_fleet_remove_cargo(player_ship_state& state,
                               const char* item_id, int count);
int player_fleet_cargo_count(const player_ship_state& state,
                             const char* item_id);

// Fit or clear one slot of a ship state. Fitting rejects unknown weapons,
// out-of-range slots and weapons that do not fit the hardpoint size.
bool player_fleet_fit_weapon(player_ship_state& state, int slot_index,
                             const char* weapon_id);
bool player_fleet_clear_weapon(player_ship_state& state, int slot_index);

// The player's hangar. Scene entry points build the player's ship from the
// active entry so fittings survive docking, undocking and warp.
class player_fleet {
public:
    player_fleet();

    int size() const { return static_cast<int>(ships_.size()); }
    bool empty() const { return ships_.empty(); }
    int active_index() const { return active_; }
    bool has_active() const {
        return active_ >= 0 && active_ < static_cast<int>(ships_.size());
    }
    void clear_active() { active_ = -1; }
    const player_ship_state& active() const { return ships_[active_]; }
    player_ship_state& active() { return ships_[active_]; }
    const player_ship_state& at(int index) const { return ships_[index]; }
    player_ship_state& at(int index) { return ships_[index]; }
    bool set_active(int index);
    bool remove(int index);
    bool add_ship(const char* class_id,
                  scene_id station = scene_id::station);
    const std::vector<player_ship_state>& ships() const { return ships_; }
    void replace_ships(std::vector<player_ship_state> ships, int active);

private:
    std::vector<player_ship_state> ships_;
    int active_ = 0;
};

int player_fleet_ships_at(const player_fleet& fleet, scene_id station);
