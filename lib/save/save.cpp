#include "save/save.hpp"

#include <raylib.h>

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>

#include "clone/clone.hpp"
#include "economy/contracts.hpp"
#include "economy/economy.hpp"
#include "economy/market.hpp"
#include "reputation/reputation.hpp"
#include "exploration/anomaly.hpp"
#include "exploration/scan.hpp"
#include "missions/mission.hpp"
#include "scenes/grid_def.hpp"
#include "scenes/scene_id.hpp"
#include "scenes/site_state.hpp"
#include "ship/player_fleet.hpp"
#include "ship/ship_class.hpp"
#include "ship/station_storage.hpp"
#include "skills/skill.hpp"

namespace {

constexpr uint8_t kMagic[4] = { 'A', 'L', 'C', 'B' };
constexpr uint16_t kFlagCompressed = 0x1;
constexpr size_t kHeaderSize = 4 + 2 + 2 + 8 + 4;
constexpr uint32_t kMaxList = 65536;

bool chunk_is(const save_chunk& chunk, save_chunk_id id) {
    return chunk.id == static_cast<uint16_t>(id);
}

save_chunk finish_chunk(save_chunk_id id, const save_writer& writer) {
    save_chunk chunk;
    chunk.id = static_cast<uint16_t>(id);
    chunk.payload = writer.data();
    return chunk;
}

void write_cargo(save_writer& w, const std::vector<cargo_entry>& items) {
    w.u32(static_cast<uint32_t>(items.size()));
    for (const cargo_entry& entry : items) {
        w.text(entry.item_id);
        w.i32(entry.count);
    }
}

bool read_cargo(save_reader& r, std::vector<cargo_entry>& items) {
    const uint32_t count = r.u32();
    if (!r.ok() || count > kMaxList) {
        return false;
    }
    items.clear();
    items.reserve(count);
    for (uint32_t i = 0; i < count; i++) {
        cargo_entry entry;
        entry.item_id = r.text();
        entry.count = r.i32();
        if (!r.ok() || entry.count < 0) {
            return false;
        }
        items.push_back(std::move(entry));
    }
    return r.ok();
}

void write_runtime(save_writer& w, const ship_runtime_state& runtime) {
    w.f32(runtime.health.shield);
    w.f32(runtime.health.armor);
    w.f32(runtime.health.structure);
    w.f32(runtime.capacitor);
    w.u32(static_cast<uint32_t>(runtime.weapons.size()));
    for (const weapon_runtime_state& weapon : runtime.weapons) {
        w.f32(weapon.cooldown);
        w.f32(weapon.beam_damage_timer);
        w.f32(weapon.cycle_progress);
        w.f32(weapon.heat);
        w.f32(weapon.integrity);
        w.boolean(weapon.online);
        w.boolean(weapon.overloaded);
        w.boolean(weapon.cycling);
    }
    w.f32(runtime.warp_in_elapsed);
    w.boolean(runtime.warp_in_active);
}

bool read_runtime(save_reader& r, ship_runtime_state& runtime) {
    runtime = {};
    runtime.health.shield = r.f32();
    runtime.health.armor = r.f32();
    runtime.health.structure = r.f32();
    runtime.capacitor = r.f32();
    const uint32_t weapon_count = r.u32();
    if (!r.ok() || weapon_count > 1024) {
        return false;
    }
    runtime.weapons.resize(weapon_count);
    for (weapon_runtime_state& weapon : runtime.weapons) {
        weapon.cooldown = r.f32();
        weapon.beam_damage_timer = r.f32();
        weapon.cycle_progress = r.f32();
        weapon.heat = r.f32();
        weapon.integrity = r.f32();
        weapon.online = r.boolean();
        weapon.overloaded = r.boolean();
        weapon.cycling = r.boolean();
        if (!r.ok()) {
            return false;
        }
    }
    runtime.warp_in_elapsed = r.f32();
    runtime.warp_in_active = r.boolean();
    return r.ok();
}

std::filesystem::path platform_fallback_dir() {
#if defined(_WIN32)
    const char* base = std::getenv("LOCALAPPDATA");
    if (base && base[0] != '\0') {
        return std::filesystem::path(base) / "Alcubierre" / "saves";
    }
    const char* profile = std::getenv("USERPROFILE");
    return std::filesystem::path(profile ? profile : ".")
        / "AppData" / "Local" / "Alcubierre" / "saves";
#elif defined(__APPLE__)
    const char* home = std::getenv("HOME");
    return std::filesystem::path(home ? home : ".")
        / "Library" / "Application Support" / "Alcubierre" / "saves";
#else
    const char* xdg = std::getenv("XDG_DATA_HOME");
    if (xdg && xdg[0] != '\0') {
        return std::filesystem::path(xdg) / "alcubierre" / "saves";
    }
    const char* home = std::getenv("HOME");
    return std::filesystem::path(home ? home : ".")
        / ".local" / "share" / "alcubierre" / "saves";
#endif
}

bool probe_writable(const std::filesystem::path& dir) {
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    if (ec) {
        return false;
    }
    const std::filesystem::path probe = dir / ".alcubierre_write_test";
    std::ofstream out(probe, std::ios::binary | std::ios::trunc);
    if (!out) {
        return false;
    }
    out.close();
    std::error_code remove_ec;
    std::filesystem::remove(probe, remove_ec);
    return true;
}

}

void save_writer::u8(uint8_t value) {
    data_.push_back(value);
}

void save_writer::u16(uint16_t value) {
    data_.push_back(static_cast<uint8_t>(value & 0xffu));
    data_.push_back(static_cast<uint8_t>((value >> 8) & 0xffu));
}

void save_writer::u32(uint32_t value) {
    for (int i = 0; i < 4; i++) {
        data_.push_back(static_cast<uint8_t>((value >> (i * 8)) & 0xffu));
    }
}

void save_writer::u64(uint64_t value) {
    for (int i = 0; i < 8; i++) {
        data_.push_back(static_cast<uint8_t>((value >> (i * 8)) & 0xffu));
    }
}

void save_writer::i32(int32_t value) {
    u32(static_cast<uint32_t>(value));
}

void save_writer::i64(int64_t value) {
    u64(static_cast<uint64_t>(value));
}

void save_writer::f32(float value) {
    uint32_t bits = 0;
    std::memcpy(&bits, &value, sizeof(bits));
    u32(bits);
}

void save_writer::text(const std::string& value) {
    u32(static_cast<uint32_t>(value.size()));
    raw(value.data(), value.size());
}

void save_writer::raw(const void* data, size_t size) {
    if (!data || size == 0) {
        return;
    }
    const uint8_t* bytes = static_cast<const uint8_t*>(data);
    data_.insert(data_.end(), bytes, bytes + size);
}

save_reader::save_reader(const uint8_t* data, size_t size)
    : data_(data)
    , size_(data ? size : 0) {}

save_reader::save_reader(const std::vector<uint8_t>& data)
    : save_reader(data.data(), data.size()) {}

bool save_reader::need(size_t count) {
    if (!ok_ || count > size_ - offset_) {
        ok_ = false;
        return false;
    }
    return true;
}

uint8_t save_reader::u8() {
    if (!need(1)) {
        return 0;
    }
    return data_[offset_++];
}

uint16_t save_reader::u16() {
    if (!need(2)) {
        return 0;
    }
    const uint16_t value =
        static_cast<uint16_t>(data_[offset_])
        | static_cast<uint16_t>(uint16_t(data_[offset_ + 1]) << 8);
    offset_ += 2;
    return value;
}

uint32_t save_reader::u32() {
    if (!need(4)) {
        return 0;
    }
    uint32_t value = 0;
    for (int i = 0; i < 4; i++) {
        value |= uint32_t(data_[offset_ + i]) << (i * 8);
    }
    offset_ += 4;
    return value;
}

uint64_t save_reader::u64() {
    if (!need(8)) {
        return 0;
    }
    uint64_t value = 0;
    for (int i = 0; i < 8; i++) {
        value |= uint64_t(data_[offset_ + i]) << (i * 8);
    }
    offset_ += 8;
    return value;
}

int32_t save_reader::i32() {
    return static_cast<int32_t>(u32());
}

int64_t save_reader::i64() {
    return static_cast<int64_t>(u64());
}

float save_reader::f32() {
    const uint32_t bits = u32();
    float value = 0.0f;
    std::memcpy(&value, &bits, sizeof(value));
    return value;
}

bool save_reader::boolean() {
    return u8() != 0;
}

std::string save_reader::text() {
    const uint32_t length = u32();
    if (!ok_ || length > remaining()) {
        ok_ = false;
        return {};
    }
    std::string out(reinterpret_cast<const char*>(data_ + offset_), length);
    offset_ += length;
    return out;
}

void save_reader::raw(void* out, size_t size) {
    if (!need(size)) {
        return;
    }
    if (out && size > 0) {
        std::memcpy(out, data_ + offset_, size);
    }
    offset_ += size;
}

const save_chunk* save_find_chunk(const save_file& file, uint16_t id) {
    for (const save_chunk& chunk : file.chunks) {
        if (chunk.id == id) {
            return &chunk;
        }
    }
    return nullptr;
}

bool save_encode(const save_file& file, std::vector<uint8_t>& out,
                 bool compress) {
    save_writer payload;
    for (const save_chunk& chunk : file.chunks) {
        payload.u16(chunk.id);
        payload.u32(static_cast<uint32_t>(chunk.payload.size()));
        payload.raw(chunk.payload.data(), chunk.payload.size());
    }
    const std::vector<uint8_t>& raw = payload.data();
    std::vector<uint8_t> stored = raw;
    uint16_t flags = 0;
    if (compress && !raw.empty()) {
        int compressed_size = 0;
        unsigned char* compressed =
            CompressData(raw.data(), static_cast<int>(raw.size()),
                         &compressed_size);
        if (compressed && compressed_size > 0
            && static_cast<size_t>(compressed_size) < raw.size()) {
            stored.assign(compressed, compressed + compressed_size);
            flags |= kFlagCompressed;
        }
        if (compressed) {
            MemFree(compressed);
        }
    }
    save_writer header;
    header.raw(kMagic, sizeof(kMagic));
    header.u16(kSaveVersion);
    header.u16(flags);
    header.u64(file.saved_at);
    header.u32(static_cast<uint32_t>(raw.size()));
    out = header.data();
    out.insert(out.end(), stored.begin(), stored.end());
    return true;
}

bool save_decode(const std::vector<uint8_t>& data, save_file& out) {
    if (data.size() < kHeaderSize) {
        return false;
    }
    save_reader header(data);
    uint8_t magic[4] = {};
    header.raw(magic, sizeof(magic));
    if (!header.ok() || std::memcmp(magic, kMagic, sizeof(kMagic)) != 0) {
        return false;
    }
    const uint16_t version = header.u16();
    if (!header.ok() || version != kSaveVersion) {
        return false;
    }
    const uint16_t flags = header.u16();
    const uint64_t saved_at = header.u64();
    const uint32_t raw_size = header.u32();
    if (!header.ok() || raw_size > (1u << 24)) {
        return false;
    }
    const size_t stored_size = data.size() - kHeaderSize;
    if (stored_size > (1u << 24)) {
        return false;
    }
    std::vector<uint8_t> raw;
    if ((flags & kFlagCompressed) != 0) {
        int decompressed_size = 0;
        unsigned char* unpacked = DecompressData(
            data.data() + kHeaderSize, static_cast<int>(stored_size),
            &decompressed_size);
        if (!unpacked) {
            return false;
        }
        if (decompressed_size < 0
            || static_cast<uint32_t>(decompressed_size) != raw_size) {
            MemFree(unpacked);
            return false;
        }
        raw.assign(unpacked, unpacked + decompressed_size);
        MemFree(unpacked);
    } else {
        if (stored_size != raw_size) {
            return false;
        }
        raw.assign(data.begin() + kHeaderSize, data.end());
    }

    save_reader reader(raw);
    save_file result;
    result.saved_at = saved_at;
    while (reader.ok() && reader.remaining() > 0) {
        if (reader.remaining() < 6) {
            return false;
        }
        save_chunk chunk;
        chunk.id = reader.u16();
        const uint32_t size = reader.u32();
        if (!reader.ok() || size > reader.remaining()) {
            return false;
        }
        chunk.payload.resize(size);
        reader.raw(chunk.payload.data(), size);
        if (!reader.ok()) {
            return false;
        }
        result.chunks.push_back(std::move(chunk));
    }
    if (!reader.ok()) {
        return false;
    }
    out = std::move(result);
    return true;
}

std::string save_directory() {
    const char* override_dir = std::getenv("ALCUBIERRE_SAVE_DIR");
    if (override_dir && override_dir[0] != '\0') {
        std::error_code ec;
        std::filesystem::create_directories(override_dir, ec);
        return override_dir;
    }
    const char* app_dir = GetApplicationDirectory();
    if (app_dir && app_dir[0] != '\0') {
        const std::filesystem::path local =
            std::filesystem::path(app_dir) / "saves";
        if (probe_writable(local)) {
            return local.string();
        }
    }
    const std::filesystem::path fallback = platform_fallback_dir();
    std::error_code ec;
    std::filesystem::create_directories(fallback, ec);
    return fallback.string();
}

std::string save_file_path(const char* name) {
    return (std::filesystem::path(save_directory()) / (name ? name : "slot1.sav"))
        .string();
}

bool save_file_exists() {
    std::error_code ec;
    return std::filesystem::exists(save_file_path(), ec);
}

bool save_write_file(const std::string& path,
                     const std::vector<uint8_t>& data) {
    std::error_code ec;
    const std::filesystem::path target(path);
    if (target.has_parent_path()) {
        std::filesystem::create_directories(target.parent_path(), ec);
    }
    const std::string temp_path = path + ".tmp";
    {
        std::ofstream out(temp_path, std::ios::binary | std::ios::trunc);
        if (!out) {
            return false;
        }
        if (!data.empty()) {
            out.write(reinterpret_cast<const char*>(data.data()),
                      static_cast<std::streamsize>(data.size()));
        }
        out.flush();
        if (!out.good()) {
            out.close();
            std::error_code remove_ec;
            std::filesystem::remove(temp_path, remove_ec);
            return false;
        }
    }
    if (std::filesystem::exists(target, ec)) {
        std::error_code copy_ec;
        std::filesystem::copy_file(
            target, path + ".bak",
            std::filesystem::copy_options::overwrite_existing, copy_ec);
    }
    std::error_code rename_ec;
    std::filesystem::rename(temp_path, target, rename_ec);
    if (rename_ec) {
        std::error_code remove_ec;
        std::filesystem::remove(target, remove_ec);
        rename_ec.clear();
        std::filesystem::rename(temp_path, target, rename_ec);
    }
    if (rename_ec) {
        std::error_code remove_ec;
        std::filesystem::remove(temp_path, remove_ec);
        return false;
    }
    return true;
}

bool save_read_file(const std::string& path, std::vector<uint8_t>& data) {
    std::ifstream in(path, std::ios::binary | std::ios::ate);
    if (!in) {
        return false;
    }
    const std::streamsize size = in.tellg();
    if (size < 0 || size > (64 << 20)) {
        return false;
    }
    in.seekg(0, std::ios::beg);
    data.resize(static_cast<size_t>(size));
    if (size > 0) {
        in.read(reinterpret_cast<char*>(data.data()), size);
    }
    if (!in) {
        data.clear();
        return false;
    }
    return true;
}

bool save_remove_file(const std::string& path) {
    std::error_code ec;
    std::filesystem::remove(path, ec);
    std::filesystem::remove(path + ".bak", ec);
    std::filesystem::remove(path + ".tmp", ec);
    return true;
}

std::string save_slot_path(int slot_index) {
    const int clamped = std::clamp(slot_index, 0, kSaveSlotCount - 1);
    return save_file_path(
        ("slot" + std::to_string(clamped + 1) + ".sav").c_str());
}

bool save_slot_exists(int slot_index) {
    const std::string path = save_slot_path(slot_index);
    std::error_code ec;
    return std::filesystem::exists(path, ec)
        || std::filesystem::exists(path + ".bak", ec);
}

bool save_read_slot_file(int slot_index, save_file& file,
                         bool* from_backup) {
    const std::string path = save_slot_path(slot_index);
    std::vector<uint8_t> bytes;
    bool decoded = save_read_file(path, bytes) && save_decode(bytes, file);
    if (!decoded) {
        bytes.clear();
        file = save_file {};
        decoded = save_read_file(path + ".bak", bytes)
            && save_decode(bytes, file);
        if (decoded && from_backup) {
            *from_backup = true;
        }
        return decoded;
    }
    if (from_backup) {
        *from_backup = false;
    }
    return true;
}

std::vector<save_slot_info> save_list_slots() {
    std::vector<save_slot_info> slots;
    slots.reserve(static_cast<size_t>(kSaveSlotCount));
    for (int i = 0; i < kSaveSlotCount; i++) {
        save_slot_info info;
        info.index = i;
        info.exists = save_slot_exists(i);
        if (!info.exists) {
            slots.push_back(std::move(info));
            continue;
        }
        save_file file;
        const bool decoded = save_read_slot_file(
            i, file, &info.from_backup);
        if (!decoded) {
            info.corrupt = true;
            slots.push_back(std::move(info));
            continue;
        }
        const save_chunk* meta_chunk = save_find_chunk(
            file, static_cast<uint16_t>(save_chunk_id::meta));
        save_meta meta;
        if (!meta_chunk || !save_decode_meta(*meta_chunk, meta)) {
            info.corrupt = true;
            slots.push_back(std::move(info));
            continue;
        }
        info.valid = true;
        info.saved_at = file.saved_at;
        info.name = meta.slot_name;
        info.aurels = meta.aurels;
        const int raw_scene = meta.docked
            ? static_cast<int>(meta.dock_origin_scene)
            : static_cast<int>(meta.scene);
        if (raw_scene >= 0
            && raw_scene <= static_cast<int>(scene_id::station_interior)) {
            const grid_def& grid =
                grid_def_for(static_cast<scene_id>(raw_scene));
            info.system = grid.system ? grid.system : "";
            info.site = grid.site ? grid.site : "";
        }
        info.ship_class = meta.ship_class;
        if (info.ship_class.empty()) {
            const save_chunk* fleet_chunk = save_find_chunk(
                file, static_cast<uint16_t>(save_chunk_id::fleet));
            player_fleet fleet;
            if (fleet_chunk && save_decode_fleet(*fleet_chunk, fleet)
                && fleet.has_active()) {
                info.ship_class = fleet.active().class_id;
            }
        }
        info.has_ship = !info.ship_class.empty();
        slots.push_back(std::move(info));
    }
    return slots;
}

bool save_delete_slot(int slot_index) {
    if (slot_index < 0 || slot_index >= kSaveSlotCount) {
        return false;
    }
    return save_remove_file(save_slot_path(slot_index));
}

bool save_rename_slot(int slot_index, const std::string& name) {
    if (slot_index < 0 || slot_index >= kSaveSlotCount
        || name.size() > 64) {
        return false;
    }
    bool from_backup = false;
    save_file file;
    if (!save_read_slot_file(slot_index, file, &from_backup)) {
        return false;
    }
    save_chunk* meta_chunk = nullptr;
    for (save_chunk& chunk : file.chunks) {
        if (chunk.id == static_cast<uint16_t>(save_chunk_id::meta)) {
            meta_chunk = &chunk;
            break;
        }
    }
    save_meta meta;
    if (!meta_chunk || !save_decode_meta(*meta_chunk, meta)) {
        return false;
    }
    meta.slot_name = name;
    *meta_chunk = save_encode_meta(meta);
    std::vector<uint8_t> bytes;
    if (!save_encode(file, bytes)) {
        return false;
    }
    const std::string path = save_slot_path(slot_index);
    if (from_backup) {
        std::error_code ec;
        std::filesystem::remove(path, ec);
    }
    return save_write_file(path, bytes);
}

save_chunk save_encode_meta(const save_meta& meta) {
    save_writer w;
    w.u16(meta.scene);
    w.boolean(meta.docked);
    w.u16(meta.dock_origin_scene);
    w.text(meta.dock_origin_region);
    w.text(meta.dock_origin_system);
    w.u32(meta.active_ship);
    w.i32(meta.aurels);
    w.boolean(meta.has_ship_pose);
    w.f32(meta.ship_x);
    w.f32(meta.ship_y);
    w.f32(meta.ship_z);
    w.f32(meta.ship_yaw_deg);
    w.boolean(meta.has_camera_orbit);
    w.f32(meta.camera_distance);
    w.f32(meta.camera_yaw);
    w.f32(meta.camera_pitch);
    w.text(meta.slot_name);
    w.text(meta.ship_class);
    return finish_chunk(save_chunk_id::meta, w);
}

bool save_decode_meta(const save_chunk& chunk, save_meta& meta) {
    if (!chunk_is(chunk, save_chunk_id::meta)) {
        return false;
    }
    save_reader r(chunk.payload);
    save_meta out;
    out.scene = r.u16();
    out.docked = r.boolean();
    out.dock_origin_scene = r.u16();
    out.dock_origin_region = r.text();
    out.dock_origin_system = r.text();
    out.active_ship = r.u32();
    out.aurels = r.i32();
    if (r.ok() && r.remaining() > 0) {
        out.has_ship_pose = r.boolean();
        out.ship_x = r.f32();
        out.ship_y = r.f32();
        out.ship_z = r.f32();
        out.ship_yaw_deg = r.f32();
    }
    if (r.ok() && r.remaining() > 0) {
        out.has_camera_orbit = r.boolean();
        out.camera_distance = r.f32();
        out.camera_yaw = r.f32();
        out.camera_pitch = r.f32();
    }
    if (r.ok() && r.remaining() > 0) {
        out.slot_name = r.text();
    }
    if (r.ok() && r.remaining() > 0) {
        out.ship_class = r.text();
    }
    if (!r.ok() || out.dock_origin_region.size() > 64
        || out.dock_origin_system.size() > 64
        || out.slot_name.size() > 64 || out.ship_class.size() > 64) {
        return false;
    }
    meta = std::move(out);
    return true;
}

save_chunk save_encode_fleet(const player_fleet& fleet) {
    save_writer w;
    const std::vector<player_ship_state>& ships = fleet.ships();
    w.u32(static_cast<uint32_t>(ships.size()));
    for (const player_ship_state& state : ships) {
        w.text(state.class_id);
        w.u32(static_cast<uint32_t>(state.weapons.size()));
        for (const std::string& weapon : state.weapons) {
            w.text(weapon);
        }
        write_cargo(w, state.cargo);
        w.u32(static_cast<uint32_t>(state.drones.size()));
        for (const player_drone_state& drone : state.drones) {
            w.text(drone.drone_id);
            w.f32(drone.health.shield);
            w.f32(drone.health.armor);
            w.f32(drone.health.structure);
        }
        w.boolean(state.has_runtime);
        write_runtime(w, state.runtime);
    }
    w.i32(fleet.active_index());
    w.u32(static_cast<uint32_t>(ships.size()));
    for (const player_ship_state& state : ships) {
        w.u16(static_cast<uint16_t>(state.station));
    }
    return finish_chunk(save_chunk_id::fleet, w);
}

bool save_decode_fleet(const save_chunk& chunk, player_fleet& fleet) {
    if (!chunk_is(chunk, save_chunk_id::fleet)) {
        return false;
    }
    save_reader r(chunk.payload);
    const uint32_t ship_count = r.u32();
    if (!r.ok() || ship_count > 256) {
        return false;
    }
    std::vector<player_ship_state> ships;
    ships.reserve(ship_count);
    for (uint32_t s = 0; s < ship_count; s++) {
        player_ship_state state;
        state.class_id = r.text();
        const uint32_t weapon_count = r.u32();
        if (!r.ok() || weapon_count > 128) {
            return false;
        }
        state.weapons.resize(weapon_count);
        for (std::string& weapon : state.weapons) {
            weapon = r.text();
        }
        if (!r.ok() || !read_cargo(r, state.cargo)) {
            return false;
        }
        const uint32_t drone_count = r.u32();
        if (!r.ok() || drone_count > 1024) {
            return false;
        }
        state.drones.resize(drone_count);
        for (player_drone_state& drone : state.drones) {
            drone.drone_id = r.text();
            drone.health.shield = r.f32();
            drone.health.armor = r.f32();
            drone.health.structure = r.f32();
            if (!r.ok()) {
                return false;
            }
        }
        state.has_runtime = r.boolean();
        if (!r.ok() || !read_runtime(r, state.runtime)) {
            return false;
        }
        ships.push_back(std::move(state));
    }
    const int32_t active = r.i32();
    if (!r.ok()) {
        return false;
    }
    if (r.remaining() > 0) {
        const uint32_t station_count = r.u32();
        if (!r.ok() || station_count != ships.size()) {
            return false;
        }
        for (uint32_t s = 0; s < station_count; s++) {
            const scene_id station = static_cast<scene_id>(r.u16());
            if (!r.ok()) {
                return false;
            }
            ships[s].station = ship_station_valid(station)
                ? station : scene_id::station;
        }
    }
    fleet.replace_ships(std::move(ships), active);
    return true;
}

save_chunk save_encode_storage(const station_storage& storage) {
    save_writer w;
    const std::vector<station_storage_entry> entries = storage.entries();
    w.u32(static_cast<uint32_t>(entries.size()));
    for (const station_storage_entry& entry : entries) {
        w.u16(static_cast<uint16_t>(entry.station));
        write_cargo(w, entry.items);
    }
    return finish_chunk(save_chunk_id::storage, w);
}

bool save_decode_storage(const save_chunk& chunk, station_storage& storage) {
    if (!chunk_is(chunk, save_chunk_id::storage)) {
        return false;
    }
    save_reader r(chunk.payload);
    const uint32_t bin_count = r.u32();
    if (!r.ok() || bin_count > 64) {
        return false;
    }
    std::vector<station_storage_entry> entries;
    entries.reserve(bin_count);
    for (uint32_t i = 0; i < bin_count; i++) {
        station_storage_entry entry;
        entry.station = static_cast<scene_id>(r.u16());
        if (!r.ok() || !read_cargo(r, entry.items)) {
            return false;
        }
        entries.push_back(std::move(entry));
    }
    if (!r.ok()) {
        return false;
    }
    storage.replace_entries(entries);
    return true;
}

save_chunk save_encode_skills(const skill_state& skills) {
    save_writer w;
    w.u32(static_cast<uint32_t>(skills.skills.size()));
    for (const skill_progress& progress : skills.skills) {
        w.i32(progress.level);
        w.f32(progress.elapsed);
    }
    w.i32(skills.active_skill);
    w.u32(static_cast<uint32_t>(skills.queue.size()));
    for (int index : skills.queue) {
        w.i32(index);
    }
    return finish_chunk(save_chunk_id::skills, w);
}

bool save_decode_skills(const save_chunk& chunk, skill_state& skills) {
    if (!chunk_is(chunk, save_chunk_id::skills)) {
        return false;
    }
    save_reader r(chunk.payload);
    skill_state_init(skills);
    const uint32_t count = r.u32();
    if (!r.ok() || count > 256) {
        return false;
    }
    for (uint32_t i = 0; i < count; i++) {
        const int32_t level = r.i32();
        const float elapsed = r.f32();
        if (!r.ok()) {
            return false;
        }
        if (i < skills.skills.size()) {
            skills.skills[i].level =
                std::clamp(level, 0, kSkillMaxLevel);
            skills.skills[i].elapsed =
                elapsed > 0.0f ? elapsed : 0.0f;
        }
    }
    const int32_t active = r.i32();
    if (!r.ok()) {
        return false;
    }
    if (active >= 0 && active < int(skills.skills.size())
        && skills.skills[static_cast<size_t>(active)].level < kSkillMaxLevel) {
        skills.active_skill = active;
    }
    if (r.remaining() >= 4) {
        const uint32_t queue_count = r.u32();
        if (!r.ok() || queue_count > 256) {
            return false;
        }
        for (uint32_t i = 0; i < queue_count; i++) {
            const int32_t index = r.i32();
            if (!r.ok() || index < 0
                || index >= int(skills.skills.size())) {
                return false;
            }
            if (int(skills.queue.size()) >= kSkillMaxQueue) {
                continue;
            }
            const int pending =
                skills.skills[static_cast<size_t>(index)].level
                + (skills.active_skill == index ? 1 : 0)
                + skill_queued_levels(skills, index);
            if (pending >= kSkillMaxLevel) {
                continue;
            }
            skills.queue.push_back(index);
        }
    }
    return true;
}

save_chunk save_encode_missions(const mission_state& missions) {
    save_writer w;
    w.u32(static_cast<uint32_t>(missions.entries.size()));
    for (const mission_entry& entry : missions.entries) {
        w.u8(static_cast<uint8_t>(entry.status));
        w.i32(entry.progress);
    }
    return finish_chunk(save_chunk_id::missions, w);
}

bool save_decode_missions(const save_chunk& chunk, mission_state& missions) {
    if (!chunk_is(chunk, save_chunk_id::missions)) {
        return false;
    }
    save_reader r(chunk.payload);
    mission_state_init(missions);
    const uint32_t count = r.u32();
    if (!r.ok() || count > 256) {
        return false;
    }
    for (uint32_t i = 0; i < count; i++) {
        const uint8_t status = r.u8();
        const int32_t progress = r.i32();
        if (!r.ok()) {
            return false;
        }
        if (i < missions.entries.size()) {
            missions.entries[i].status = status <= 3
                ? static_cast<mission_status>(status)
                : mission_status::available;
            missions.entries[i].progress = std::max(0, progress);
        }
    }
    return r.ok();
}

save_chunk save_encode_manufacturing(
    const manufacturing_state& manufacturing) {
    save_writer w;
    const manufacturing_job& job = manufacturing.job;
    w.boolean(job.active);
    if (job.active) {
        w.u16(static_cast<uint16_t>(job.station));
        w.text(job.blueprint_id ? job.blueprint_id : "");
        w.u32(static_cast<uint32_t>(std::max(0, job.output_count)));
        w.f32(job.elapsed);
        w.f32(job.duration);
    }
    return finish_chunk(save_chunk_id::manufacturing, w);
}

bool save_decode_manufacturing(const save_chunk& chunk,
                               manufacturing_state& manufacturing) {
    if (!chunk_is(chunk, save_chunk_id::manufacturing)) {
        return false;
    }
    save_reader r(chunk.payload);
    manufacturing.job = {};
    const bool active = r.boolean();
    if (!r.ok()) {
        return false;
    }
    if (!active) {
        return true;
    }
    const scene_id station = static_cast<scene_id>(r.u16());
    const std::string blueprint_id = r.text();
    const uint32_t output_count = r.u32();
    const float elapsed = r.f32();
    const float duration = r.f32();
    if (!r.ok()) {
        return false;
    }
    const blueprint_recipe* recipe =
        find_blueprint_recipe(blueprint_id.c_str());
    if (recipe) {
        manufacturing.job.active = true;
        manufacturing.job.station = station;
        manufacturing.job.blueprint_id = recipe->blueprint_id;
        manufacturing.job.output_id = recipe->output_id;
        manufacturing.job.output_count = static_cast<int>(output_count);
        manufacturing.job.elapsed = std::max(0.0f, elapsed);
        manufacturing.job.duration = std::max(0.0f, duration);
    }
    return true;
}

save_chunk save_encode_exploration(const scan_state& scan,
                                   const anomaly_state& anomalies) {
    save_writer w;
    w.u32(static_cast<uint32_t>(scan.signals.size()));
    for (const signal_progress& progress : scan.signals) {
        w.f32(progress.scan_progress);
        w.boolean(progress.resolved);
        w.boolean(progress.completed);
    }
    w.u32(static_cast<uint32_t>(anomalies.entries.size()));
    for (const anomaly_progress& entry : anomalies.entries) {
        w.boolean(entry.completed);
    }
    w.u32(anomalies.spawn_seed);
    for (const anomaly_progress& entry : anomalies.entries) {
        w.f32(entry.respawn_remaining);
        w.f32(entry.bearing_offset);
        w.f32(entry.radius_scale);
    }
    return finish_chunk(save_chunk_id::exploration, w);
}

bool save_decode_exploration(const save_chunk& chunk, scan_state& scan,
                             anomaly_state& anomalies) {
    if (!chunk_is(chunk, save_chunk_id::exploration)) {
        return false;
    }
    save_reader r(chunk.payload);
    scan_state_init(scan);
    anomaly_state_init(anomalies);
    const uint32_t signal_count = r.u32();
    if (!r.ok() || signal_count > 128) {
        return false;
    }
    for (uint32_t i = 0; i < signal_count; i++) {
        const float progress = r.f32();
        const bool resolved = r.boolean();
        const bool completed = r.boolean();
        if (!r.ok()) {
            return false;
        }
        if (i < scan.signals.size()) {
            scan.signals[i].scan_progress =
                std::clamp(progress, 0.0f, 1.0f);
            scan.signals[i].resolved = resolved;
            scan.signals[i].completed = completed;
        }
    }
    const uint32_t anomaly_count = r.u32();
    if (!r.ok() || anomaly_count > 128) {
        return false;
    }
    for (uint32_t i = 0; i < anomaly_count; i++) {
        const bool completed = r.boolean();
        if (!r.ok()) {
            return false;
        }
        if (i < anomalies.entries.size()) {
            anomalies.entries[i].completed = completed;
            if (completed) {
                anomalies.entries[i].respawn_remaining =
                    kAnomalyRespawnSeconds;
            }
        }
    }
    if (r.remaining() > 0) {
        const size_t tail_needed =
            4 + anomalies.entries.size() * 12;
        if (r.remaining() < tail_needed) {
            return false;
        }
        anomalies.spawn_seed = r.u32();
        for (size_t i = 0; i < anomalies.entries.size(); i++) {
            const float remaining = r.f32();
            const float bearing = r.f32();
            const float radius = r.f32();
            if (!r.ok()) {
                return false;
            }
            anomalies.entries[i].respawn_remaining =
                std::max(0.0f, remaining);
            anomalies.entries[i].bearing_offset = bearing;
            anomalies.entries[i].radius_scale =
                std::clamp(radius, 0.05f, 4.0f);
        }
    }
    return r.ok();
}

save_chunk save_encode_site_states(const site_state_store& store) {
    save_writer w;
    const std::vector<site_state>& sites = store.sites();
    uint32_t site_count = 0;
    for (const site_state& site : sites) {
        if (!site.asteroid_fields.empty() || !site.ships.empty()
            || !site.wrecks.empty() || !site.containers_looted.empty()) {
            site_count++;
        }
    }
    w.u32(site_count);
    for (size_t i = 0; i < sites.size(); i++) {
        const site_state& site = sites[i];
        if (site.asteroid_fields.empty() && site.ships.empty()
            && site.wrecks.empty() && site.containers_looted.empty()) {
            continue;
        }
        w.u16(static_cast<uint16_t>(i));
        w.u32(static_cast<uint32_t>(site.asteroid_fields.size()));
        for (const asteroid_field_state& field : site.asteroid_fields) {
            w.u32(static_cast<uint32_t>(field.changes.size()));
            for (const asteroid_rock_state& change : field.changes) {
                w.i32(change.index);
                w.i32(change.reserve);
            }
        }
        w.u32(static_cast<uint32_t>(site.ships.size()));
        for (const ship_runtime_state& runtime : site.ships) {
            write_runtime(w, runtime);
        }
        w.u32(static_cast<uint32_t>(site.wrecks.size()));
        for (const wreck_state& wreck : site.wrecks) {
            w.text(wreck.class_id);
            w.f32(wreck.position.x);
            w.f32(wreck.position.y);
            w.f32(wreck.position.z);
            w.f32(wreck.yaw_deg);
            write_cargo(w, wreck.cargo);
            write_cargo(w, wreck.salvage);
        }
        size_t looted_count = 0;
        for (bool looted : site.containers_looted) {
            if (looted) {
                looted_count++;
            }
        }
        w.u32(static_cast<uint32_t>(looted_count));
        for (size_t c = 0; c < site.containers_looted.size(); c++) {
            if (site.containers_looted[c]) {
                w.u32(static_cast<uint32_t>(c));
            }
        }
    }
    uint32_t respawn_count = 0;
    for (const site_state& site : sites) {
        for (const asteroid_field_state& field : site.asteroid_fields) {
            for (const asteroid_rock_state& change : field.changes) {
                if (change.reserve <= 0 && change.respawn_remaining >= 0.0f) {
                    respawn_count++;
                }
            }
        }
    }
    if (respawn_count > 0) {
        w.u32(respawn_count);
        for (size_t i = 0; i < sites.size(); i++) {
            const site_state& site = sites[i];
            for (size_t f = 0; f < site.asteroid_fields.size(); f++) {
                for (const asteroid_rock_state& change :
                     site.asteroid_fields[f].changes) {
                    if (change.reserve <= 0
                        && change.respawn_remaining >= 0.0f) {
                        w.u16(static_cast<uint16_t>(i));
                        w.u32(static_cast<uint32_t>(f));
                        w.i32(change.index);
                        w.f32(change.respawn_remaining);
                    }
                }
            }
        }
    }
    return finish_chunk(save_chunk_id::site_states, w);
}

bool save_decode_site_states(const save_chunk& chunk,
                             site_state_store& store) {
    if (!chunk_is(chunk, save_chunk_id::site_states)) {
        return false;
    }
    save_reader r(chunk.payload);
    store.replace_sites({});
    const uint32_t site_count = r.u32();
    if (!r.ok() || site_count > 64) {
        return false;
    }
    for (uint32_t s = 0; s < site_count; s++) {
        const uint16_t site_id = r.u16();
        if (!r.ok() || site_id > static_cast<uint16_t>(scene_id::station_interior)) {
            return false;
        }
        site_state& site = store.for_site(static_cast<scene_id>(site_id));
        const uint32_t field_count = r.u32();
        if (!r.ok() || field_count > 64) {
            return false;
        }
        site.asteroid_fields.resize(field_count);
        for (asteroid_field_state& field : site.asteroid_fields) {
            const uint32_t change_count = r.u32();
            if (!r.ok() || change_count > kMaxList) {
                return false;
            }
            field.changes.resize(change_count);
            for (asteroid_rock_state& change : field.changes) {
                change.index = r.i32();
                change.reserve = r.i32();
                if (!r.ok()) {
                    return false;
                }
            }
        }
        const uint32_t ship_count = r.u32();
        if (!r.ok() || ship_count > 256) {
            return false;
        }
        site.ships.resize(ship_count);
        for (ship_runtime_state& runtime : site.ships) {
            if (!read_runtime(r, runtime)) {
                return false;
            }
        }
        const uint32_t wreck_count = r.u32();
        if (!r.ok() || wreck_count > 256) {
            return false;
        }
        site.wrecks.resize(wreck_count);
        for (wreck_state& wreck : site.wrecks) {
            wreck.class_id = r.text();
            wreck.position.x = r.f32();
            wreck.position.y = r.f32();
            wreck.position.z = r.f32();
            wreck.yaw_deg = r.f32();
            if (!r.ok() || !read_cargo(r, wreck.cargo)
                || !read_cargo(r, wreck.salvage)) {
                return false;
            }
        }
        const uint32_t looted_count = r.u32();
        if (!r.ok() || looted_count > kMaxList) {
            return false;
        }
        for (uint32_t c = 0; c < looted_count; c++) {
            const uint32_t index = r.u32();
            if (!r.ok()) {
                return false;
            }
            if (index < kMaxList) {
                if (site.containers_looted.size() <= index) {
                    site.containers_looted.resize(index + 1, false);
                }
                site.containers_looted[index] = true;
            }
        }
    }
    if (r.remaining() >= 4) {
        const uint32_t respawn_count = r.u32();
        if (!r.ok() || respawn_count > kMaxList) {
            return false;
        }
        for (uint32_t i = 0; i < respawn_count; i++) {
            const uint16_t site_id = r.u16();
            const uint32_t field_index = r.u32();
            const int32_t rock_index = r.i32();
            const float remaining = r.f32();
            if (!r.ok()) {
                return false;
            }
            if (site_id > static_cast<uint16_t>(scene_id::station_interior)) {
                continue;
            }
            const site_state* existing =
                store.find(static_cast<scene_id>(site_id));
            if (!existing
                || field_index >= existing->asteroid_fields.size()) {
                continue;
            }
            site_state& site = store.for_site(static_cast<scene_id>(site_id));
            asteroid_field_state& field = site.asteroid_fields[field_index];
            for (asteroid_rock_state& change : field.changes) {
                if (change.index == rock_index && change.reserve <= 0) {
                    change.respawn_remaining = remaining;
                    break;
                }
            }
        }
    }
    return r.ok();
}

save_chunk save_encode_market(const market_state& market) {
    save_writer w;
    w.f32(static_cast<float>(market.clock));
    w.f32(static_cast<float>(market.npc_refresh_at));
    w.u32(market.next_order_id);
    w.u32(static_cast<uint32_t>(market.seeded_stations.size()));
    for (scene_id station : market.seeded_stations) {
        w.u16(static_cast<uint16_t>(station));
    }
    w.u32(static_cast<uint32_t>(market.orders.size()));
    for (const market_order& order : market.orders) {
        w.u32(order.id);
        w.boolean(order.npc);
        w.u8(static_cast<uint8_t>(order.side));
        w.u16(static_cast<uint16_t>(order.station));
        w.text(order.item_id);
        w.i32(order.price);
        w.i32(order.quantity);
        w.f32(static_cast<float>(order.expires_at));
    }
    w.u32(static_cast<uint32_t>(market.history.size()));
    bool any_repair = false;
    for (const market_trade& trade : market.history) {
        w.f32(static_cast<float>(trade.timestamp));
        w.u8(static_cast<uint8_t>(trade.side));
        w.u16(static_cast<uint16_t>(trade.station));
        w.text(trade.item_id);
        w.i32(trade.price);
        w.i32(trade.quantity);
        if (trade.kind != market_trade_kind::item) {
            any_repair = true;
        }
    }
    if (any_repair) {
        for (const market_trade& trade : market.history) {
            w.u8(static_cast<uint8_t>(trade.kind));
        }
    }
    return finish_chunk(save_chunk_id::market, w);
}

bool save_decode_market(const save_chunk& chunk, market_state& market) {
    if (!chunk_is(chunk, save_chunk_id::market)) {
        return false;
    }
    save_reader r(chunk.payload);
    market_state decoded;
    market_state_init(decoded);
    decoded.clock = std::max(0.0f, r.f32());
    decoded.npc_refresh_at = std::max(0.0f, r.f32());
    decoded.next_order_id = r.u32();
    const uint32_t station_count = r.u32();
    if (!r.ok() || station_count > 64) {
        return false;
    }
    for (uint32_t i = 0; i < station_count; i++) {
        const uint16_t station = r.u16();
        if (!r.ok()
            || station > static_cast<uint16_t>(scene_id::station_interior)) {
            return false;
        }
        decoded.seeded_stations.push_back(static_cast<scene_id>(station));
    }
    const uint32_t order_count = r.u32();
    if (!r.ok() || order_count > kMaxList) {
        return false;
    }
    decoded.orders.reserve(order_count);
    for (uint32_t i = 0; i < order_count; i++) {
        market_order order;
        order.id = r.u32();
        order.npc = r.boolean();
        const uint8_t side = r.u8();
        const uint16_t station = r.u16();
        order.item_id = r.text();
        order.price = r.i32();
        order.quantity = r.i32();
        order.expires_at = r.f32();
        if (!r.ok() || side > 1 || order.price <= 0 || order.quantity <= 0
            || station > static_cast<uint16_t>(scene_id::station_interior)
            || !find_item(order.item_id.c_str())) {
            return false;
        }
        order.side = static_cast<order_side>(side);
        order.station = static_cast<scene_id>(station);
        if (order.id >= decoded.next_order_id) {
            decoded.next_order_id = order.id + 1;
        }
        decoded.orders.push_back(std::move(order));
    }
    if (r.remaining() >= 4) {
        const uint32_t trade_count = r.u32();
        if (!r.ok() || trade_count > 256) {
            return false;
        }
        decoded.history.reserve(
            std::min<size_t>(trade_count, kMarketTradeHistoryLimit));
        for (uint32_t i = 0; i < trade_count; i++) {
            market_trade trade;
            trade.timestamp = std::max(0.0f, r.f32());
            const uint8_t side = r.u8();
            const uint16_t station = r.u16();
            trade.item_id = r.text();
            trade.price = r.i32();
            trade.quantity = r.i32();
            if (!r.ok() || side > 1 || trade.price <= 0
                || trade.quantity <= 0 || trade.item_id.empty()
                || station > static_cast<uint16_t>(scene_id::station_interior)) {
                return false;
            }
            trade.side = static_cast<order_side>(side);
            trade.kind = market_trade_kind::item;
            trade.station = static_cast<scene_id>(station);
            decoded.history.push_back(std::move(trade));
        }
        if (!decoded.history.empty()
            && r.remaining() >= decoded.history.size()) {
            for (market_trade& trade : decoded.history) {
                const uint8_t kind = r.u8();
                if (!r.ok() || kind > 1) {
                    return false;
                }
                trade.kind = static_cast<market_trade_kind>(kind);
            }
        }
        for (const market_trade& trade : decoded.history) {
            if (trade.kind == market_trade_kind::item
                && !find_item(trade.item_id.c_str())) {
                return false;
            }
        }
        if (decoded.history.size() > kMarketTradeHistoryLimit) {
            decoded.history.erase(
                decoded.history.begin(),
                decoded.history.begin()
                    + static_cast<std::ptrdiff_t>(
                        decoded.history.size()
                        - kMarketTradeHistoryLimit));
        }
    }
    market = std::move(decoded);
    return r.ok();
}

save_chunk save_encode_contracts(const contract_state& contracts) {
    save_writer w;
    w.u32(static_cast<uint32_t>(contracts.entries.size()));
    for (const contract_entry& entry : contracts.entries) {
        w.u8(static_cast<uint8_t>(entry.status));
        w.f32(entry.remaining);
    }
    return finish_chunk(save_chunk_id::contracts, w);
}

bool save_decode_contracts(const save_chunk& chunk, contract_state& contracts) {
    if (!chunk_is(chunk, save_chunk_id::contracts)) {
        return false;
    }
    save_reader r(chunk.payload);
    contract_state decoded;
    contract_state_init(decoded);
    const uint32_t count = r.u32();
    if (!r.ok() || count > 256) {
        return false;
    }
    for (uint32_t i = 0; i < count; i++) {
        const uint8_t status = r.u8();
        const float remaining = r.f32();
        if (!r.ok() || status > 2) {
            return false;
        }
        if (i < decoded.entries.size()) {
            decoded.entries[i].status =
                static_cast<contract_status>(status);
            decoded.entries[i].remaining = std::max(0.0f, remaining);
        }
    }
    contracts = std::move(decoded);
    return r.ok();
}

save_chunk save_encode_reputation(const reputation_state& reputation) {
    save_writer w;
    w.u32(static_cast<uint32_t>(kFactionCount));
    for (int i = 0; i < kFactionCount; i++) {
        w.i32(reputation.standing[i]);
    }
    return finish_chunk(save_chunk_id::reputation, w);
}

bool save_decode_reputation(const save_chunk& chunk,
                            reputation_state& reputation) {
    if (!chunk_is(chunk, save_chunk_id::reputation)) {
        return false;
    }
    save_reader r(chunk.payload);
    const uint32_t count = r.u32();
    if (!r.ok() || count > 64) {
        return false;
    }
    reputation_state decoded;
    reputation_state_init(decoded);
    for (uint32_t i = 0; i < count; i++) {
        const int standing = r.i32();
        if (!r.ok()) {
            return false;
        }
        if (i < static_cast<uint32_t>(kFactionCount)) {
            decoded.standing[i] =
                std::clamp(standing, kReputationMin, kReputationMax);
        }
    }
    reputation = decoded;
    return r.ok();
}

save_chunk save_encode_clone(const clone_state& clone) {
    save_writer w;
    w.u16(static_cast<uint16_t>(clone.home_station));
    for (int i = 0; i < kImplantSlotCount; i++) {
        const char* implant_id = clone.implants[i];
        w.text(implant_id ? implant_id : "");
    }
    return finish_chunk(save_chunk_id::clone, w);
}

bool save_decode_clone(const save_chunk& chunk, clone_state& clone) {
    if (!chunk_is(chunk, save_chunk_id::clone)) {
        return false;
    }
    save_reader r(chunk.payload);
    clone_state decoded;
    clone_state_init(decoded);
    const uint16_t station = r.u16();
    if (!r.ok() || !clone_station_valid(static_cast<scene_id>(station))) {
        return false;
    }
    decoded.home_station = static_cast<scene_id>(station);
    for (int i = 0; i < kImplantSlotCount; i++) {
        const std::string implant_id = r.text();
        if (!r.ok()) {
            return false;
        }
        if (implant_id.empty()) {
            continue;
        }
        const implant_def* def = find_implant(implant_id.c_str());
        if (!def || static_cast<int>(def->slot) != i
            || !find_item(def->id)) {
            return false;
        }
        decoded.implants[i] = def->id;
    }
    clone = decoded;
    return r.ok();
}

void save_apply_offline(skill_state& skills, manufacturing_state& manufacturing,
                        uint64_t elapsed_seconds, float skill_speed_mult) {
    if (elapsed_seconds == 0) {
        return;
    }
    const float elapsed = static_cast<float>(elapsed_seconds);
    skill_update(skills, elapsed * std::max(skill_speed_mult, 0.01f));
    manufacturing_update(manufacturing, elapsed);
}

void save_apply_offline_sites(site_state_store& sites,
                              uint64_t elapsed_seconds) {
    if (elapsed_seconds == 0) {
        return;
    }
    const float elapsed = static_cast<float>(elapsed_seconds);
    const size_t count = sites.sites().size();
    for (size_t i = 0; i < count; i++) {
        site_state& site = sites.for_site(static_cast<scene_id>(i));
        for (asteroid_field_state& field : site.asteroid_fields) {
            advance_asteroid_field_state(field, elapsed);
        }
    }
}
