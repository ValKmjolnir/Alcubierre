#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

class player_fleet;
class station_storage;
class site_state_store;
struct skill_state;
struct mission_state;
struct manufacturing_state;
struct scan_state;
struct anomaly_state;
struct market_state;
struct contract_state;
struct reputation_state;
struct clone_state;

// Little-endian byte writer with bounds-free append.
class save_writer {
public:
    void u8(uint8_t value);
    void u16(uint16_t value);
    void u32(uint32_t value);
    void u64(uint64_t value);
    void i32(int32_t value);
    void i64(int64_t value);
    void f32(float value);
    void boolean(bool value) { u8(value ? 1 : 0); }
    void text(const std::string& value);
    void raw(const void* data, size_t size);
    const std::vector<uint8_t>& data() const { return data_; }

private:
    std::vector<uint8_t> data_;
};

// Bounds-checked reader; any underflow sets ok() to false.
class save_reader {
public:
    save_reader(const uint8_t* data, size_t size);
    explicit save_reader(const std::vector<uint8_t>& data);

    bool ok() const { return ok_; }
    size_t remaining() const { return ok_ ? size_ - offset_ : 0; }
    uint8_t u8();
    uint16_t u16();
    uint32_t u32();
    uint64_t u64();
    int32_t i32();
    int64_t i64();
    float f32();
    bool boolean();
    std::string text();
    void raw(void* out, size_t size);

private:
    bool need(size_t count);

    const uint8_t* data_ = nullptr;
    size_t size_ = 0;
    size_t offset_ = 0;
    bool ok_ = true;
};

struct save_chunk {
    uint16_t id = 0;
    std::vector<uint8_t> payload;
};

struct save_file {
    uint64_t saved_at = 0;
    std::vector<save_chunk> chunks;
};

constexpr uint16_t kSaveVersion = 1;

const save_chunk* save_find_chunk(const save_file& file, uint16_t id);

// File container: magic "ALCB", version, flags (DEFLATE), saved_at, raw size,
// then the chunk table. Unknown chunks are preserved and skipped by readers.
bool save_encode(const save_file& file, std::vector<uint8_t>& out,
                 bool compress = true);
bool save_decode(const std::vector<uint8_t>& data, save_file& out);

// Directory: ALCUBIERRE_SAVE_DIR override, else <exe>/saves, falling back to
// the platform user data directory when the executable directory is read-only.
std::string save_directory();
std::string save_file_path(const char* name = "slot1.sav");
bool save_file_exists();
// Atomic write via .tmp + rename; keeps the previous file as .bak.
bool save_write_file(const std::string& path, const std::vector<uint8_t>& data);
bool save_read_file(const std::string& path, std::vector<uint8_t>& data);
bool save_remove_file(const std::string& path);

constexpr int kSaveSlotCount = 6;

struct save_slot_info {
    int index = 0;
    bool exists = false;
    bool valid = false;
    bool corrupt = false;
    bool from_backup = false;
    bool has_ship = false;
    std::string name;
    uint64_t saved_at = 0;
    std::string system;
    std::string site;
    std::string ship_class;
    int32_t aurels = 0;
};

// Save slots are 0-based indexes: 0 -> slot1.sav, 5 -> slot6.sav.
std::string save_slot_path(int slot_index);
bool save_slot_exists(int slot_index);
bool save_read_slot_file(int slot_index, save_file& file,
                         bool* from_backup = nullptr);
std::vector<save_slot_info> save_list_slots();
bool save_delete_slot(int slot_index);
bool save_rename_slot(int slot_index, const std::string& name);

enum class save_chunk_id : uint16_t {
    meta = 1,
    fleet = 2,
    storage = 3,
    skills = 4,
    missions = 5,
    manufacturing = 6,
    exploration = 7,
    site_states = 8,
    market = 9,
    contracts = 10,
    reputation = 11,
    clone = 12
};

struct save_meta {
    uint16_t scene = 0;
    bool docked = false;
    uint16_t dock_origin_scene = 0;
    std::string dock_origin_region;
    std::string dock_origin_system;
    uint32_t active_ship = 0;
    int32_t aurels = 0;
    // Trailing optional fields: older saves simply omit them.
    bool has_ship_pose = false;
    float ship_x = 0.0f;
    float ship_y = 0.0f;
    float ship_z = 0.0f;
    float ship_yaw_deg = 0.0f;
    bool has_camera_orbit = false;
    float camera_distance = 0.0f;
    float camera_yaw = 0.0f;
    float camera_pitch = 0.0f;
    std::string slot_name;
    std::string ship_class;
};

// Per-system chunks; every chunk lands in the file as id + payload.
save_chunk save_encode_meta(const save_meta& meta);
bool save_decode_meta(const save_chunk& chunk, save_meta& meta);
save_chunk save_encode_fleet(const player_fleet& fleet);
bool save_decode_fleet(const save_chunk& chunk, player_fleet& fleet);
save_chunk save_encode_storage(const station_storage& storage);
bool save_decode_storage(const save_chunk& chunk, station_storage& storage);
save_chunk save_encode_skills(const skill_state& skills);
bool save_decode_skills(const save_chunk& chunk, skill_state& skills);
save_chunk save_encode_missions(const mission_state& missions);
bool save_decode_missions(const save_chunk& chunk, mission_state& missions);
save_chunk save_encode_manufacturing(const manufacturing_state& manufacturing);
bool save_decode_manufacturing(const save_chunk& chunk,
                               manufacturing_state& manufacturing);
save_chunk save_encode_exploration(const scan_state& scan,
                                   const anomaly_state& anomalies);
bool save_decode_exploration(const save_chunk& chunk, scan_state& scan,
                             anomaly_state& anomalies);
save_chunk save_encode_site_states(const site_state_store& store);
bool save_decode_site_states(const save_chunk& chunk, site_state_store& store);
save_chunk save_encode_market(const market_state& market);
bool save_decode_market(const save_chunk& chunk, market_state& market);
save_chunk save_encode_contracts(const contract_state& contracts);
bool save_decode_contracts(const save_chunk& chunk, contract_state& contracts);
save_chunk save_encode_reputation(const reputation_state& reputation);
bool save_decode_reputation(const save_chunk& chunk,
                            reputation_state& reputation);
save_chunk save_encode_clone(const clone_state& clone);
bool save_decode_clone(const save_chunk& chunk, clone_state& clone);

// Offline time advances training and manufacturing without a cap.
void save_apply_offline(skill_state& skills, manufacturing_state& manufacturing,
                        uint64_t elapsed_seconds,
                        float skill_speed_mult = 1.0f);
// Advances asteroid respawn timers stored in per-site state.
void save_apply_offline_sites(site_state_store& sites,
                              uint64_t elapsed_seconds);
