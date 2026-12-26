#include "exploration/anomaly.hpp"

#include <raylib.h>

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

}

const anomaly_def* anomaly_definitions() {
    return kAnomalies;
}

int anomaly_definition_count() {
    return kAnomalyCount;
}

void anomaly_state_init(anomaly_state& state) {
    state.entries.assign(static_cast<size_t>(kAnomalyCount), anomaly_progress {});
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
    state.entries[static_cast<size_t>(index)].completed = true;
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
