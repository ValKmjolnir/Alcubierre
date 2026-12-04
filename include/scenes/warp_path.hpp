#pragma once

#include <raylib.h>

#include "utils/units.hpp"

constexpr Vector3 kWarpDirection { -0.5144958f, 0.0f, -0.8574929f };
constexpr Vector3 kGateDirection { 0.8660254f, 0.0f, -0.5f };
constexpr Vector3 kBeltDirection { -0.3f, 0.0f, 0.9539392f };
constexpr Vector3 kFleetStarPosition { 0.0f, 50.0f, 3000.0f };
constexpr float kWarpUnitsPerAu = 14959787070.0f;
constexpr float kWarpUnitsPerLy = kWarpUnitsPerAu * float(kAuPerLy);
// KEPLER <-> CYGNUS is the only interstellar hop. Anchors inside one system
// use the AU table in system_layout instead.
constexpr float kWarpSystemDistanceLy = 4.2f;
constexpr float kWarpSystemDistance = kWarpSystemDistanceLy * kWarpUnitsPerLy;
constexpr float kWarpCorridorDistance = 20000.0f;
constexpr float kWarpArrivalDistance = 1200.0f;
constexpr float kWarpStationYawDeg = 20.0f;
