#include "exploration/probe.hpp"

namespace {

constexpr const char* kProbeItemId = "probe_core";

}

int probe_cargo_count(const std::vector<cargo_entry>& cargo) {
    return cargo_count(cargo, kProbeItemId);
}

bool probe_can_launch(const probe_state& state, int cargo_available) {
    return state.in_space >= 0
        && state.in_space < kProbeMaxInSpace
        && cargo_available > 0;
}

bool probe_launch(probe_state& state, std::vector<cargo_entry>& cargo) {
    if (!probe_can_launch(state, probe_cargo_count(cargo))) {
        return false;
    }
    if (!cargo_remove(cargo, kProbeItemId, 1)) {
        return false;
    }
    state.in_space++;
    return true;
}

int probe_recall(probe_state& state, std::vector<cargo_entry>& cargo) {
    if (state.in_space <= 0) {
        return 0;
    }
    const int recovered = state.in_space;
    if (!cargo_add(cargo, kProbeItemId, recovered)) {
        return 0;
    }
    state.in_space = 0;
    return recovered;
}

void probe_lose_all(probe_state& state) {
    state.in_space = 0;
}

float probe_scan_speed_multiplier(const probe_state& state) {
    if (state.in_space <= 1) {
        return 1.0f;
    }
    const int active = state.in_space < kProbeMaxInSpace
        ? state.in_space
        : kProbeMaxInSpace;
    return 1.0f + kProbeScanSpeedPerExtra * float(active - 1);
}
