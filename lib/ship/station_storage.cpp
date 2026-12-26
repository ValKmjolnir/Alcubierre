#include "ship/station_storage.hpp"

#include "economy/economy.hpp"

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
    if (count <= 0 || !find_item(item_id)) {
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

std::vector<station_storage_entry> station_storage::entries() const {
    std::vector<station_storage_entry> out;
    out.reserve(bins_.size());
    for (const bin& entry : bins_) {
        out.push_back(station_storage_entry { entry.station, entry.items });
    }
    return out;
}

void station_storage::replace_entries(
    const std::vector<station_storage_entry>& entries) {
    bins_.clear();
    for (const station_storage_entry& entry : entries) {
        bin target { entry.station, {} };
        for (const cargo_entry& item : entry.items) {
            if (item.count > 0 && find_item(item.item_id.c_str())) {
                cargo_add(target.items, item.item_id.c_str(), item.count);
            }
        }
        if (!target.items.empty()) {
            bins_.push_back(std::move(target));
        }
    }
}

bool station_storage::transfer_from_ship(scene_id station,
                                         player_ship_state& ship,
                                         const char* item_id, int count) {
    if (!find_item(item_id) || count <= 0) {
        return false;
    }
    if (::cargo_count(ship.cargo, item_id) < count) {
        return false;
    }
    if (!cargo_remove(ship.cargo, item_id, count)) {
        return false;
    }
    if (!add_cargo(station, item_id, count)) {
        cargo_add(ship.cargo, item_id, count);
        return false;
    }
    return true;
}

bool station_storage::transfer_to_ship(scene_id station,
                                       player_ship_state& ship,
                                       const char* item_id, int count) {
    if (!find_item(item_id) || count <= 0) {
        return false;
    }
    if (cargo_count(station, item_id) < count) {
        return false;
    }
    if (!remove_cargo(station, item_id, count)) {
        return false;
    }
    if (!cargo_add(ship.cargo, item_id, count)) {
        add_cargo(station, item_id, count);
        return false;
    }
    return true;
}
