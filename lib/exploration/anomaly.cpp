#include "exploration/anomaly.hpp"

#include <raylib.h>
#include <raymath.h>

#include <cmath>

#include "scenes/system_layout.hpp"
#include "scenes/warp_path.hpp"

namespace {

const anomaly_def kAnomalies[] = {
    { "kepler_patrol", "PATROL OUTPOST", "KEPLER", signal_kind::combat,
      scene_id::kepler_patrol },
    { "cygnus_cache", "SEALED CACHE", "CYGNUS", signal_kind::data,
      scene_id::cygnus_cache },
};

constexpr int kAnomalyCount =
    int(sizeof(kAnomalies) / sizeof(kAnomalies[0]));

const anomaly_def* anomaly_at(int index) {
    if (index < 0 || index >= kAnomalyCount) {
        return nullptr;
    }
    return &kAnomalies[index];
}

uint32_t mix_bits(uint32_t value) {
    value ^= value >> 16;
    value *= 0x7feb352du;
    value ^= value >> 15;
    value *= 0x846ca68bu;
    value ^= value >> 16;
    return value;
}

uint32_t random_bits(anomaly_state& state, int index) {
    state.spawn_seed = mix_bits(
        state.spawn_seed + 0x9e3779b9u
        + static_cast<uint32_t>(index) * 0x85ebca6bu);
    return state.spawn_seed;
}

void respawn_entry(anomaly_state& state, int index) {
    anomaly_progress& entry = state.entries[static_cast<size_t>(index)];
    const uint32_t angle_bits = random_bits(state, index);
    const uint32_t radius_bits = random_bits(state, index);
    const float angle_unit =
        float(angle_bits & 0xffffffu) / float(0x1000000u);
    const float radius_unit =
        float(radius_bits & 0xffffu) / float(0xffffu);
    entry.completed = false;
    entry.respawn_remaining = 0.0f;
    entry.bearing_offset = angle_unit * 2.0f * PI - PI;
    entry.radius_scale = 0.75f + radius_unit * 0.55f;
}

Vector3 anomaly_map_position(const anomaly_state& state, int index) {
    const anomaly_def* def = anomaly_at(index);
    if (!def) {
        return {};
    }
    const Vector3 base = site_map_coordinate(def->site);
    const float radius = sqrtf(base.x * base.x + base.z * base.z);
    float angle = atan2f(base.x, base.z);
    float radius_scale = 1.0f;
    if (index >= 0 && index < int(state.entries.size())) {
        const anomaly_progress& entry =
            state.entries[static_cast<size_t>(index)];
        angle += entry.bearing_offset;
        radius_scale = entry.radius_scale;
    }
    return {
        sinf(angle) * radius * radius_scale,
        base.y,
        cosf(angle) * radius * radius_scale
    };
}

}

const anomaly_def* anomaly_definitions() {
    return kAnomalies;
}

int anomaly_definition_count() {
    return kAnomalyCount;
}

void anomaly_state_init(anomaly_state& state, uint32_t spawn_seed) {
    state.entries.assign(static_cast<size_t>(kAnomalyCount), anomaly_progress {});
    state.spawn_seed = spawn_seed;
}

bool anomaly_is_completed(const anomaly_state& state, int index) {
    if (index < 0 || index >= int(state.entries.size())) {
        return false;
    }
    return state.entries[static_cast<size_t>(index)].completed;
}

bool anomaly_can_warp(const anomaly_state& state, int index) {
    if (!anomaly_at(index) || index >= int(state.entries.size())) {
        return false;
    }
    return !state.entries[static_cast<size_t>(index)].completed;
}

void anomaly_complete(anomaly_state& state, int index) {
    if (index < 0 || index >= int(state.entries.size())) {
        return;
    }
    anomaly_progress& entry = state.entries[static_cast<size_t>(index)];
    if (entry.completed) {
        return;
    }
    entry.completed = true;
    entry.respawn_remaining = kAnomalyRespawnSeconds;
}

int anomaly_for_site(scene_id site) {
    for (int i = 0; i < kAnomalyCount; i++) {
        if (kAnomalies[i].site == site) {
            return i;
        }
    }
    return -1;
}

int anomaly_indices_in_system(const char* system, int* out_indices,
                              int max_count) {
    if (!system || !out_indices || max_count <= 0) {
        return 0;
    }
    int count = 0;
    for (int i = 0; i < kAnomalyCount && count < max_count; i++) {
        if (TextIsEqual(kAnomalies[i].system, system)) {
            out_indices[count++] = i;
        }
    }
    return count;
}

uint32_t anomaly_advance(anomaly_state& state, float dt,
                         int paused_index) {
    if (dt <= 0.0f) {
        return 0;
    }
    uint32_t respawned = 0;
    for (int i = 0; i < int(state.entries.size()); i++) {
        anomaly_progress& entry = state.entries[static_cast<size_t>(i)];
        if (!entry.completed || i == paused_index) {
            continue;
        }
        entry.respawn_remaining -= dt;
        if (entry.respawn_remaining <= 0.0f) {
            respawn_entry(state, i);
            respawned |= (1u << static_cast<unsigned int>(i));
        }
    }
    return respawned;
}

Vector3 anomaly_direction(const anomaly_state& state, int index,
                          scene_id from) {
    const anomaly_def* def = anomaly_at(index);
    if (!def) {
        return { 0.0f, 0.0f, 1.0f };
    }
    Vector3 from_map = site_map_coordinate(from);
    const int from_anomaly = anomaly_for_site(from);
    if (from_anomaly >= 0) {
        from_map = anomaly_map_position(state, from_anomaly);
    }
    const Vector3 delta = Vector3Subtract(
        anomaly_map_position(state, index), from_map);
    if (Vector3Length(delta) < 0.001f) {
        return { 0.0f, 0.0f, 1.0f };
    }
    return Vector3Normalize(delta);
}

Vector3 anomaly_site_direction(const anomaly_state& state, int index,
                               scene_id to) {
    return Vector3Negate(anomaly_direction(state, index, to));
}

float anomaly_distance_au(const anomaly_state& state, int index,
                          scene_id from) {
    const anomaly_def* def = anomaly_at(index);
    if (!def) {
        return 0.0f;
    }
    if (from == def->site) {
        return 0.0f;
    }
    const float base_au = site_distance_au(from, def->site);
    const Vector3 static_from_map = site_map_coordinate(from);
    const float old_distance = Vector3Distance(
        static_from_map, site_map_coordinate(def->site));
    if (old_distance < 0.001f) {
        return base_au;
    }
    Vector3 from_map = static_from_map;
    const int from_anomaly = anomaly_for_site(from);
    if (from_anomaly >= 0) {
        from_map = anomaly_map_position(state, from_anomaly);
    }
    const float new_distance = Vector3Distance(
        from_map, anomaly_map_position(state, index));
    return base_au * (new_distance / old_distance);
}

float anomaly_site_distance_au(const anomaly_state& state, int index,
                               scene_id to) {
    return anomaly_distance_au(state, index, to);
}

Vector3 anomaly_anchor_position(const anomaly_state& state, int index,
                                scene_id from) {
    const float units = anomaly_distance_au(state, index, from)
        * kWarpUnitsPerAu;
    return Vector3Scale(anomaly_direction(state, index, from), units);
}

Vector3 anomaly_map_marker_position(const anomaly_state& state, int index,
                                    scene_id from) {
    return Vector3Scale(anomaly_direction(state, index, from),
                        kWarpCorridorDistance);
}

Vector3 anomaly_star_position(const anomaly_state& state, int index) {
    const anomaly_def* def = anomaly_at(index);
    if (!def) {
        return { 0.0f, 0.0f, 1.0f };
    }
    const Vector3 base = site_map_coordinate(def->site);
    return Vector3Subtract(
        Vector3Add(site_star_position(def->site), base),
        anomaly_map_position(state, index));
}

Vector3 anomaly_star_direction(const anomaly_state& state, int index) {
    const Vector3 offset = anomaly_star_position(state, index);
    if (Vector3Length(offset) < 0.001f) {
        return { 0.0f, 0.0f, 1.0f };
    }
    return Vector3Normalize(offset);
}

Vector3 anomaly_black_hole_position(const anomaly_state& state, int index) {
    const anomaly_def* def = anomaly_at(index);
    if (!def) {
        return { 0.0f, 0.0f, 1.0f };
    }
    const Vector3 base = site_map_coordinate(def->site);
    return Vector3Subtract(
        Vector3Add(site_black_hole_position(def->site), base),
        anomaly_map_position(state, index));
}

Vector3 anomaly_black_hole_direction(const anomaly_state& state, int index) {
    const Vector3 offset = anomaly_black_hole_position(state, index);
    if (Vector3Length(offset) < 0.001f) {
        return { 0.0f, 0.0f, 1.0f };
    }
    return Vector3Normalize(offset);
}
