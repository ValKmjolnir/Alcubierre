#pragma once

#include <vector>

#include "scenes/scene_id.hpp"

enum class signal_kind {
    relic,
    data,
    combat
};

struct signal_def {
    const char* id;
    const char* name;
    const char* system;
    signal_kind kind;
    scene_id site;
    int cycles_required;
    float cycle_seconds;
};

const signal_def* signal_definitions();
int signal_definition_count();

enum class signal_state {
    unknown,
    resolved,
    completed
};

struct signal_progress {
    float scan_progress = 0.0f;
    bool resolved = false;
    bool completed = false;
};

// Per-run scanning state. Only one scan cycle runs at a time; each finished
// cycle advances the targeted signal by 1 / cycles_required.
struct scan_state {
    std::vector<signal_progress> signals;
    int active_signal = -1;
    float cycle_elapsed = 0.0f;
};

void scan_state_init(scan_state& state);
signal_state scan_signal_state(const scan_state& state, int index);
float scan_signal_progress(const scan_state& state, int index);
int scan_active_signal(const scan_state& state);
float scan_cycle_progress(const scan_state& state);
bool scan_can_start_cycle(const scan_state& state, int index,
                          const char* current_system);
bool scan_start_cycle(scan_state& state, int index, const char* current_system);
void scan_update(scan_state& state, float dt, const char* current_system,
                 float speed_multiplier = 1.0f);
void scan_cancel_cycle(scan_state& state);
bool scan_can_warp(const scan_state& state, int index);
void scan_complete_signal(scan_state& state, int index);
int scan_signal_for_site(scene_id site);
int scan_signals_in_system(const char* system, int* out_indices, int max_count);
const char* signal_kind_label(signal_kind kind);
