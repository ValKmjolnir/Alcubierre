#include "combat/warp_driver.hpp"

#include <raylib.h>
#include <raymath.h>

#include <cmath>

#include "rendering/warp.hpp"
#include "scenes/warp_path.hpp"
#include "ship/ship.hpp"

#include "combat/warp_timing.hpp"

namespace {

constexpr float kAlignTurnDegPerSec = 30.0f;

constexpr float kWarpArrivalSeconds = 3.5f;
constexpr float kWarpArrivalHoldSeconds = 0.5f;
constexpr float kWarpPeakFactor = 4.5f;
constexpr float kWarpPeakBeta = 0.9f;
constexpr float kWarpArrivalResidual = 0.35f;

// Tunnel envelope as a fraction of the spool. The destination is revealed by
// the same fade, so the target scene cannot show up while the tunnel is strong.
constexpr float kTunnelRampInEnd = 0.15f;
constexpr float kTunnelFadeStart = 0.55f;
constexpr float kTunnelFadeEnd = 0.95f;

Vector3 ship_forward(const ship& s) {
    return Vector3Transform(
        Vector3 { 0.0f, 0.0f, -1.0f },
        MatrixRotateY(s.yaw_deg() * DEG2RAD));
}

} // namespace

void warp_driver::reset() {
    aligning_ = false;
    warp_after_alignment_ = false;
    align_target_yaw_ = 0.0f;
    anchor_ = {};

    stage_ = stage::idle;
    stage_time_ = 0.0f;
    start_position_ = {};
    end_position_ = {};
    destination_ = scene_id::fleet;
}

Vector3 warp_driver::corridor_end_position(const Vector3& player, const Vector3& anchor) {
    const Vector3 to_anchor = Vector3Subtract(anchor, player);
    const float distance = Vector3Length(to_anchor);
    if (distance < 0.001f) {
        return player;
    }

    return Vector3Add(
        player,
        Vector3Scale(
            to_anchor,
            (kWarpCorridorDistance - kWarpArrivalDistance) / distance));
}

bool warp_driver::start_alignment(const ship& player, const Vector3& anchor,
                                  bool warp_after, scene_id destination) {
    if (stage_ != stage::idle) {
        return false;
    }

    const Vector3 direction = Vector3Subtract(anchor, player.position());
    if (fabsf(direction.x) < 1e-4f && fabsf(direction.z) < 1e-4f) {
        return false;
    }

    anchor_ = anchor;
    warp_after_alignment_ = warp_after;
    destination_ = destination;
    align_target_yaw_ = atan2f(-direction.x, -direction.z) * RAD2DEG;
    aligning_ = true;
    TraceLog(LOG_DEBUG, "anchor: aligning to %.1f deg", align_target_yaw_);
    return true;
}

bool warp_driver::begin_warp(ship& player, warp_renderer& warp) {
    const Vector3 to_anchor = Vector3Subtract(anchor_, player.position());
    const float distance = Vector3Length(to_anchor);
    if (distance < 0.001f) {
        return false;
    }
    warp.set_velocity(Vector3 { 0.0f, 0.0f, 0.0f });
    warp.set_warp_factor(0.0f);

    start_position_ = player.position();
    end_position_ = corridor_end_position(start_position_, anchor_);

    stage_ = stage::spooling;
    stage_time_ = 0.0f;
    TraceLog(LOG_INFO, "warp: spooling");
    return true;
}

warp_driver::event warp_driver::update(float dt, ship& player,
                                       warp_renderer& warp) {
    if (aligning_) {
        if (!player.align_yaw_to(
                align_target_yaw_, kAlignTurnDegPerSec, dt)) {
            return event::none;
        }

        aligning_ = false;
        TraceLog(LOG_DEBUG, "anchor: alignment complete");

        if (!warp_after_alignment_) {
            return event::none;
        }
        warp_after_alignment_ = false;
        TraceLog(LOG_DEBUG, "anchor: warp after alignment");
        return begin_warp(player, warp) ? event::started : event::none;
    }

    if (stage_ == stage::idle) {
        return event::none;
    }

    stage_time_ += dt;

    if (stage_ == stage::spooling) {
        const float elapsed = stage_time_;
        const float progress = warp_timing::progress(elapsed);
        const float speed = warp_timing::speed_shape(elapsed);
        const float attack = warp_timing::smooth01(elapsed / warp_timing::kAccelSeconds);
        const float envelope = attack
            * (kWarpArrivalResidual + (1.0f - kWarpArrivalResidual) * speed);
        const Vector3 forward = ship_forward(player);
        warp.set_warp_factor(kWarpPeakFactor * envelope);
        warp.set_visual_velocity(Vector3Scale(forward, kWarpPeakBeta * envelope));
        warp.set_relativity_velocity(Vector3Scale(forward, kWarpPeakBeta * speed));
        player.set_position(Vector3Add(
            start_position_,
            Vector3Scale(
                Vector3Subtract(end_position_, start_position_),
                progress)));

        if (elapsed < warp_timing::kSpoolSeconds) {
            return event::none;
        }

        stage_ = stage::idle;
        stage_time_ = 0.0f;
        return event::jump;
    }

    const float fade_t = Clamp(
        (stage_time_ - kWarpArrivalHoldSeconds)
            / (kWarpArrivalSeconds - kWarpArrivalHoldSeconds),
        0.0f, 1.0f);
    const float s = warp_timing::smooth01(fade_t);
    warp.set_warp_factor(
        kWarpPeakFactor * kWarpArrivalResidual * (1.0f - s));
    warp.set_visual_velocity(Vector3Scale(
        ship_forward(player),
        kWarpPeakBeta * kWarpArrivalResidual * (1.0f - s)));
    warp.set_relativity_velocity(Vector3 { 0.0f, 0.0f, 0.0f });

    if (fade_t < 1.0f) {
        return event::none;
    }

    stage_ = stage::idle;
    stage_time_ = 0.0f;
    warp.set_warp_factor(0.0f);
    warp.set_velocity(Vector3 { 0.0f, 0.0f, 0.0f });
    TraceLog(LOG_INFO, "warp: arrival complete");
    return event::finished;
}

void warp_driver::begin_arrival(ship& player, warp_renderer& warp) {
    stage_ = stage::arriving;
    stage_time_ = 0.0f;
    warp.set_warp_factor(kWarpPeakFactor * kWarpArrivalResidual);
    warp.set_visual_velocity(Vector3Scale(
        ship_forward(player),
        kWarpPeakBeta * kWarpArrivalResidual));
    warp.set_relativity_velocity(Vector3 { 0.0f, 0.0f, 0.0f });
}

float warp_driver::spool_acceleration() const {
    if (stage_ != stage::spooling) {
        return 1.0f;
    }
    return warp_timing::smooth01(stage_time_ / warp_timing::kAccelSeconds);
}

float warp_driver::travel_progress() const {
    if (stage_ != stage::spooling) {
        return 1.0f;
    }
    return warp_timing::progress(stage_time_);
}

float warp_driver::tunnel_amount() const {
    if (stage_ != stage::spooling) {
        return 0.0f;
    }

    const float p = Clamp(stage_time_ / warp_timing::kSpoolSeconds, 0.0f, 1.0f);
    const float ramp_in = warp_timing::smooth01(p / kTunnelRampInEnd);
    const float ramp_out = 1.0f - warp_timing::smooth01(
        (p - kTunnelFadeStart) / (kTunnelFadeEnd - kTunnelFadeStart));
    return ramp_in * ramp_out;
}

float warp_driver::destination_reveal() const {
    if (stage_ != stage::spooling) {
        return 0.0f;
    }

    const float p = Clamp(stage_time_ / warp_timing::kSpoolSeconds, 0.0f, 1.0f);
    return warp_timing::smooth01(
        (p - kTunnelFadeStart) / (kTunnelFadeEnd - kTunnelFadeStart));
}
