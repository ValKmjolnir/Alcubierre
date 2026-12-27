#pragma once

enum class ship_ai_behavior {
    orbit,
    keep_range,
    stationary
};

enum class ship_ai_order {
    none,
    approach,
    orbit,
    keep_range
};

constexpr float kShipAiOrbitFactor = 0.6f;
constexpr float kShipAiKeepRangeFactor = 0.85f;
constexpr float kShipAiHysteresis = 0.15f;

struct ship_ai_profile {
    ship_ai_behavior behavior = ship_ai_behavior::orbit;
    float orbit_factor = kShipAiOrbitFactor;
    float keep_range_factor = kShipAiKeepRangeFactor;
    float hysteresis = kShipAiHysteresis;
};

struct ship_ai_state {
    bool engaged = false;
    float preferred_range = 0.0f;
    ship_ai_order last_order = ship_ai_order::none;
};

struct ship_ai_decision {
    ship_ai_order order = ship_ai_order::none;
    float range = 0.0f;
};

ship_ai_profile ship_ai_profile_for(ship_ai_behavior behavior);

// Preferred engagement distance derived from the ship's longest weapon range
// and clamped so it never sits inside the two hulls.
float ship_ai_engagement_range(const ship_ai_profile& profile,
                               float max_weapon_range, float ship_length,
                               float target_length);

// Hysteresis decision: approach until inside the engage band, then orbit or
// keep range; fall back to approach only once the target leaves the wider
// disengage band.
ship_ai_decision ship_ai_update(const ship_ai_profile& profile,
                                ship_ai_state& state,
                                float max_weapon_range, float ship_length,
                                float target_length, bool has_target,
                                float target_distance);
