#pragma once

#include <raylib.h>

#include <cstdint>
#include <vector>

#include "exploration/scan.hpp"
#include "scenes/scene_id.hpp"

constexpr float kAnomalyRespawnSeconds = 300.0f;

// Cosmic anomalies are visible on arrival, need no probes, and vanish once
// the site is cleared. They return after a cooldown at a fresh system position.
struct anomaly_def {
    const char* id;
    const char* name;
    const char* system;
    signal_kind kind;
    scene_id site;
};

const anomaly_def* anomaly_definitions();
int anomaly_definition_count();

struct anomaly_progress {
    bool completed = false;
    float respawn_remaining = 0.0f;
    float bearing_offset = 0.0f;
    float radius_scale = 1.0f;
};

struct anomaly_state {
    std::vector<anomaly_progress> entries;
    uint32_t spawn_seed = 1;
};

void anomaly_state_init(anomaly_state& state, uint32_t spawn_seed = 1);
bool anomaly_is_completed(const anomaly_state& state, int index);
bool anomaly_can_warp(const anomaly_state& state, int index);
void anomaly_complete(anomaly_state& state, int index);
int anomaly_for_site(scene_id site);
int anomaly_indices_in_system(const char* system, int* out_indices,
                              int max_count);

// Advances respawn timers and returns a bitmask of anomalies that respawned
// this call; their site state should be cleared by the caller.
uint32_t anomaly_advance(anomaly_state& state, float dt,
                         int paused_index = -1);
Vector3 anomaly_direction(const anomaly_state& state, int index,
                          scene_id from);
Vector3 anomaly_site_direction(const anomaly_state& state, int index,
                               scene_id to);
float anomaly_distance_au(const anomaly_state& state, int index,
                          scene_id from);
float anomaly_site_distance_au(const anomaly_state& state, int index,
                               scene_id to);
Vector3 anomaly_anchor_position(const anomaly_state& state, int index,
                                scene_id from);
Vector3 anomaly_map_marker_position(const anomaly_state& state, int index,
                                    scene_id from);
Vector3 anomaly_star_position(const anomaly_state& state, int index);
Vector3 anomaly_star_direction(const anomaly_state& state, int index);
Vector3 anomaly_black_hole_position(const anomaly_state& state, int index);
Vector3 anomaly_black_hole_direction(const anomaly_state& state, int index);
