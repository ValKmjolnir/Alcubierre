#include "ai/ship_ai.hpp"

#include <algorithm>

namespace {

constexpr float kMinRangeHullScale = 0.75f;

}

ship_ai_profile ship_ai_profile_for(ship_ai_behavior behavior) {
    ship_ai_profile profile;
    profile.behavior = behavior;
    return profile;
}

float ship_ai_engagement_range(const ship_ai_profile& profile,
                               float max_weapon_range, float ship_length,
                               float target_length) {
    if (profile.behavior == ship_ai_behavior::stationary
        || max_weapon_range <= 0.0f) {
        return 0.0f;
    }
    const float factor = profile.behavior == ship_ai_behavior::keep_range
        ? profile.keep_range_factor : profile.orbit_factor;
    const float min_range =
        std::max(ship_length + target_length, 1.0f) * kMinRangeHullScale;
    return std::max(max_weapon_range * factor, min_range);
}

ship_ai_decision ship_ai_update(const ship_ai_profile& profile,
                                ship_ai_state& state,
                                float max_weapon_range, float ship_length,
                                float target_length, bool has_target,
                                float target_distance) {
    ship_ai_decision decision;
    if (profile.behavior == ship_ai_behavior::stationary || !has_target) {
        state.engaged = false;
        state.preferred_range = 0.0f;
        state.last_order = ship_ai_order::none;
        return decision;
    }
    const float preferred = ship_ai_engagement_range(
        profile, max_weapon_range, ship_length, target_length);
    if (preferred <= 0.0f) {
        state.engaged = false;
        state.preferred_range = 0.0f;
        state.last_order = ship_ai_order::none;
        return decision;
    }
    state.preferred_range = preferred;
    const float engage_distance = preferred * (1.0f + profile.hysteresis);
    const float disengage_distance =
        preferred * (1.0f + profile.hysteresis * 3.0f);
    if (!state.engaged) {
        if (target_distance <= engage_distance) {
            state.engaged = true;
        }
    } else if (target_distance > disengage_distance) {
        state.engaged = false;
    }
    if (state.engaged) {
        decision.order = profile.behavior == ship_ai_behavior::keep_range
            ? ship_ai_order::keep_range : ship_ai_order::orbit;
    } else {
        decision.order = ship_ai_order::approach;
    }
    decision.range = preferred;
    state.last_order = decision.order;
    return decision;
}
