#include "ship/station_storage.hpp"

#include "combat/weapon_def.hpp"
#include "ship/ore_def.hpp"

station_storage::bin* station_storage::find_bin(scene_id station) {
    for (bin& entry : bins_) {
        if (entry.station == station) {
            return &entry;
        }
    }
    return nullptr;
}

const station_storage::bin* station_storage::find_bin(scene_id station) const {
    for (const bin& entry : bins_) {
        if (entry.station == station) {
            return &entry;
        }
    }
    return nullptr;
}

bool station_storage::add_cargo(scene_id station, const char* item_id,
                                int count) {
    if (count <= 0 || (!find_weapon(item_id) && !find_ore(item_id))) {
        return false;
    }
    bin* target = find_bin(station);
    if (!target) {
        bins_.push_back(bin { station, {} });
        target = &bins_.back();
    }
    return cargo_add(target->items, item_id, count);
}

bool station_storage::remove_cargo(scene_id station, const char* item_id,
                                   int count) {
    bin* target = find_bin(station);
    if (!target) {
        return false;
    }
    return cargo_remove(target->items, item_id, count);
}

int station_storage::cargo_count(scene_id station, const char* item_id) const {
    const bin* target = find_bin(station);
    return target ? ::cargo_count(target->items, item_id) : 0;
}

const std::vector<cargo_entry>& station_storage::cargo(scene_id station) const {
    static const std::vector<cargo_entry> empty;
    const bin* target = find_bin(station);
    return target ? target->items : empty;
}
