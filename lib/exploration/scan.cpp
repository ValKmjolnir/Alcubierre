#include "exploration/scan.hpp"

#include <raylib.h>

namespace {

const signal_def kSignals[] = {
    {
        "kepler_relic", "RUINED COMPLEX", "KEPLER", signal_kind::relic,
        scene_id::kepler_relic, 3, 10.0f
    },
    {
        "cygnus_data", "DATA VAULT", "CYGNUS", signal_kind::data,
        scene_id::cygnus_data, 4, 10.0f
    },
    {
        "cygnus_combat", "MERCENARY OUTPOST", "CYGNUS", signal_kind::combat,
        scene_id::cygnus_combat, 5, 10.0f
    },
};

constexpr int kSignalCount = int(sizeof(kSignals) / sizeof(kSignals[0]));

const signal_def* signal_at(int index) {
    if (index < 0 || index >= kSignalCount) {
        return nullptr;
    }
    return &kSignals[index];
}

}

const signal_def* signal_definitions() {
    return kSignals;
}

int signal_definition_count() {
    return kSignalCount;
}

void scan_state_init(scan_state& state) {
    state.signals.assign(static_cast<size_t>(kSignalCount), signal_progress {});
    state.active_signal = -1;
    state.cycle_elapsed = 0.0f;
}

signal_state scan_signal_state(const scan_state& state, int index) {
    if (index < 0 || index >= int(state.signals.size())) {
        return signal_state::unknown;
    }
    const signal_progress& progress = state.signals[static_cast<size_t>(index)];
    if (progress.completed) {
        return signal_state::completed;
    }
    if (progress.resolved) {
        return signal_state::resolved;
    }
    return signal_state::unknown;
}

float scan_signal_progress(const scan_state& state, int index) {
    if (index < 0 || index >= int(state.signals.size())) {
        return 0.0f;
    }
    return state.signals[static_cast<size_t>(index)].scan_progress;
}

int scan_active_signal(const scan_state& state) {
    return state.active_signal;
}

float scan_cycle_progress(const scan_state& state) {
    const int index = state.active_signal;
    if (index < 0 || index >= int(state.signals.size())) {
        return 0.0f;
    }
    const signal_def* def = signal_at(index);
    if (!def || def->cycle_seconds <= 0.0f) {
        return 0.0f;
    }
    const float t = state.cycle_elapsed / def->cycle_seconds;
    if (t < 0.0f) {
        return 0.0f;
    }
    if (t > 1.0f) {
        return 1.0f;
    }
    return t;
}

bool scan_can_start_cycle(const scan_state& state, int index,
                          const char* current_system) {
    const signal_def* def = signal_at(index);
    if (!def || index >= int(state.signals.size())) {
        return false;
    }
    if (state.active_signal >= 0) {
        return false;
    }
    const signal_progress& progress = state.signals[static_cast<size_t>(index)];
    if (progress.resolved || progress.completed) {
        return false;
    }
    if (!current_system || !TextIsEqual(def->system, current_system)) {
        return false;
    }
    return true;
}

bool scan_start_cycle(scan_state& state, int index, const char* current_system) {
    if (!scan_can_start_cycle(state, index, current_system)) {
        return false;
    }
    state.active_signal = index;
    state.cycle_elapsed = 0.0f;
    return true;
}

void scan_update(scan_state& state, float dt, const char* current_system,
                 float speed_multiplier) {
    if (state.active_signal < 0) {
        return;
    }
    const int index = state.active_signal;
    const signal_def* def = signal_at(index);
    if (!def || index >= int(state.signals.size())) {
        state.active_signal = -1;
        state.cycle_elapsed = 0.0f;
        return;
    }
    if (!current_system || !TextIsEqual(def->system, current_system)) {
        state.active_signal = -1;
        state.cycle_elapsed = 0.0f;
        return;
    }
    if (def->cycle_seconds <= 0.0f || def->cycles_required <= 0) {
        state.active_signal = -1;
        state.cycle_elapsed = 0.0f;
        return;
    }

    const float speed = speed_multiplier > 0.0f ? speed_multiplier : 0.0f;
    state.cycle_elapsed += dt * speed;
    if (state.cycle_elapsed < def->cycle_seconds) {
        return;
    }

    state.cycle_elapsed = 0.0f;
    state.active_signal = -1;
    signal_progress& progress = state.signals[static_cast<size_t>(index)];
    progress.scan_progress +=
        1.0f / static_cast<float>(def->cycles_required);
    if (progress.scan_progress >= 1.0f) {
        progress.scan_progress = 1.0f;
        progress.resolved = true;
    }
}

void scan_cancel_cycle(scan_state& state) {
    state.active_signal = -1;
    state.cycle_elapsed = 0.0f;
}

bool scan_can_warp(const scan_state& state, int index) {
    if (index < 0 || index >= int(state.signals.size())) {
        return false;
    }
    const signal_progress& progress = state.signals[static_cast<size_t>(index)];
    return progress.resolved && !progress.completed;
}

void scan_complete_signal(scan_state& state, int index) {
    if (index < 0 || index >= int(state.signals.size())) {
        return;
    }
    signal_progress& progress = state.signals[static_cast<size_t>(index)];
    progress.completed = true;
    if (state.active_signal == index) {
        scan_cancel_cycle(state);
    }
}

int scan_signal_for_site(scene_id site) {
    for (int i = 0; i < kSignalCount; i++) {
        if (kSignals[i].site == site) {
            return i;
        }
    }
    return -1;
}

int scan_signals_in_system(const char* system, int* out_indices,
                           int max_count) {
    if (!system || !out_indices || max_count <= 0) {
        return 0;
    }
    int count = 0;
    for (int i = 0; i < kSignalCount && count < max_count; i++) {
        if (TextIsEqual(kSignals[i].system, system)) {
            out_indices[count++] = i;
        }
    }
    return count;
}

const char* signal_kind_label(signal_kind kind) {
    switch (kind) {
    case signal_kind::relic: return "RELIC";
    case signal_kind::data: return "DATA";
    case signal_kind::combat: return "COMBAT";
    }
    return "SIGNAL";
}
