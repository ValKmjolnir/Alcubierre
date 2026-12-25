#include "ship/warp_in_ship.hpp"

#include <raylib.h>
#include <raymath.h>
#include <rlgl.h>

#include <cmath>

#include "combat/warp_timing.hpp"

namespace {

constexpr warp_timing::profile kArrivalProfile { 1.3f, 4.2f, 0.7f };
constexpr float kArrivalSeconds = warp_timing::total(kArrivalProfile);

Texture2D glow_texture() {
    static Texture2D texture = [] {
        Image image = GenImageColor(64, 64, BLANK);
        auto* pixels = static_cast<Color*>(image.data);
        for (int y = 0; y < 64; ++y) {
            for (int x = 0; x < 64; ++x) {
                const float dx = (x + 0.5f - 32.0f) / 32.0f;
                const float dy = (y + 0.5f - 32.0f) / 32.0f;
                const float d2 = dx * dx + dy * dy;
                const float falloff = d2 < 1.0f ? 1.0f - d2 : 0.0f;
                const float a = Clamp(
                    (expf(-d2 * 7.0f) + 0.35f * expf(-d2 * 2.0f)) * falloff,
                    0.0f, 1.0f);
                pixels[y * 64 + x] = Color {
                    255, 255, 255, static_cast<unsigned char>(255.0f * a)
                };
            }
        }
        Texture2D result = LoadTextureFromImage(image);
        UnloadImage(image);
        SetTextureFilter(result, TEXTURE_FILTER_BILINEAR);
        SetTextureWrap(result, TEXTURE_WRAP_CLAMP);
        return result;
    }();
    return texture;
}

}

warp_in_ship::warp_in_ship(mesh_renderer& renderer, const ship_class_def& cls,
                           const Vector3& start, const Vector3& end, float yaw_deg)
    : ship(renderer, cls, start, yaw_deg)
    , start_(start)
    , end_(end) {}

void warp_in_ship::update(float dt) {
    if (warping_) {
        if (destroyed()) {
            warping_ = false;
        } else {
            elapsed_ += dt;
            set_position_unsynced(Vector3Lerp(
                start_, end_, warp_timing::progress(elapsed_, kArrivalProfile)));
            if (elapsed_ >= kArrivalSeconds) {
                set_position_unsynced(end_);
                warping_ = false;
            }
        }
    }
    ship::update(dt);
}

ship_runtime_state warp_in_ship::runtime_state() const {
    ship_runtime_state state;
    write_runtime_state(state);
    return state;
}

void warp_in_ship::write_runtime_state(ship_runtime_state& state) const {
    ship::write_runtime_state(state);
    state.warp_in_elapsed = elapsed_;
    state.warp_in_active = warping_;
}

void warp_in_ship::restore_runtime_state(const ship_runtime_state& state) {
    ship::restore_runtime_state(state);
    elapsed_ = Clamp(state.warp_in_elapsed, 0.0f, kArrivalSeconds);
    warping_ = state.warp_in_active
        && elapsed_ < kArrivalSeconds
        && !destroyed();
    if (warping_) {
        set_position(Vector3Lerp(
            start_, end_, warp_timing::progress(elapsed_, kArrivalProfile)));
    } else {
        elapsed_ = kArrivalSeconds;
        set_position(end_);
    }
}

void warp_in_ship::draw(const camera_3d& cam, int window_height) const {
    ship::draw(cam, window_height);

    if (!warping_ || destroyed()) {
        return;
    }

    const float intensity = warp_timing::speed_shape(elapsed_, kArrivalProfile);
    if (intensity <= 0.001f) {
        return;
    }

    const Texture2D texture = glow_texture();
    const Vector3 center = position();
    const float core_size = 10.0f + 8.0f * intensity;
    const float halo_size = 26.0f + 22.0f * intensity;

    rlDisableDepthTest();
    rlDisableDepthMask();
    BeginBlendMode(BLEND_ADDITIVE);
    DrawBillboard(
        cam.get_camera(), texture, center, halo_size,
        Color { 80, 150, 255, static_cast<unsigned char>(90.0f * intensity) });
    DrawBillboard(
        cam.get_camera(), texture, center, core_size,
        Color { 170, 225, 255, static_cast<unsigned char>(220.0f * intensity) });
    rlDrawRenderBatchActive();
    EndBlendMode();
    rlEnableDepthMask();
    rlEnableDepthTest();
}
