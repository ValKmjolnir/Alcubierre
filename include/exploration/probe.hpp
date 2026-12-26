#pragma once

#include <vector>

#include "ship/player_fleet.hpp"

constexpr int kProbeMaxInSpace = 8;
constexpr float kProbeScanSpeedPerExtra = 0.25f;

// Probes launched into the current system. Launching moves one probe out of
// the ship's cargo hold; recalling returns every probe in space; leaving the
// system or losing the ship clears them without returning anything.
struct probe_state {
    int in_space = 0;
};

int probe_cargo_count(const std::vector<cargo_entry>& cargo);
bool probe_can_launch(const probe_state& state, int cargo_available);
bool probe_launch(probe_state& state, std::vector<cargo_entry>& cargo);
int probe_recall(probe_state& state, std::vector<cargo_entry>& cargo);
void probe_lose_all(probe_state& state);
float probe_scan_speed_multiplier(const probe_state& state);
