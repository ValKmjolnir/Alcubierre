#pragma once

#include <vector>

#include "exploration/scan.hpp"
#include "scenes/scene_id.hpp"

// Cosmic anomalies are visible on arrival, need no probes, and vanish once
// the site is cleared.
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
};

struct anomaly_state {
    std::vector<anomaly_progress> entries;
};

void anomaly_state_init(anomaly_state& state);
bool anomaly_is_completed(const anomaly_state& state, int index);
bool anomaly_can_warp(const anomaly_state& state, int index);
void anomaly_complete(anomaly_state& state, int index);
int anomaly_for_site(scene_id site);
int anomaly_indices_in_system(const char* system, int* out_indices,
                              int max_count);
