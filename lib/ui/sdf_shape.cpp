#include "ui/sdf_shape.hpp"

#include <cmath>

#include "utils/shader_manager.hpp"

namespace {

constexpr float kDegToRad = 0.017453292519943295f;
constexpr float kTwoPi = 6.283185307179586f;
constexpr int kFallbackSegments = 48;

struct sdf_state {
    Shader shader {};
    bool loaded = false;
    bool attempted = false;
    int rect_loc = -1;
    int params_loc = -1;
    int color_loc = -1;
};

sdf_state& state() {
    static sdf_state current;
    if (!current.attempted) {
        current.attempted = true;
        auto res = shader_manager::instance().load(
            "sdf_shape.vs", "sdf_shape.fs");
        current.shader = res.shader;
        current.loaded = res.success;
        if (!current.loaded) {
            TraceLog(LOG_WARNING, "SDF shape shaders failed to load");
            return current;
        }
        current.rect_loc = GetShaderLocation(current.shader, "u_rect");
        current.params_loc = GetShaderLocation(current.shader, "u_params");
        current.color_loc = GetShaderLocation(current.shader, "u_color");
    }
    return current;
}

void color_vec4(const Color& color, float out[4]) {
    out[0] = color.r / 255.0f;
    out[1] = color.g / 255.0f;
    out[2] = color.b / 255.0f;
    out[3] = color.a / 255.0f;
}

}

namespace sdf_shape {

void draw_disc(Vector2 center, float radius, Color color) {
    draw_ring(center, 0.0f, radius, 0.0f, 360.0f, color);
}

void draw_ring(Vector2 center, float inner_radius, float outer_radius,
               float start_angle, float end_angle, Color color) {
    if (outer_radius <= 0.0f || end_angle <= start_angle) {
        return;
    }
    const float inner = fmaxf(inner_radius, 0.0f);
    if (inner >= outer_radius) {
        return;
    }

    sdf_state& st = state();
    if (!st.loaded || st.rect_loc < 0 || st.params_loc < 0
        || st.color_loc < 0) {
        DrawRing(center, inner, outer_radius, start_angle, end_angle,
                 kFallbackSegments, color);
        return;
    }

    const float span_degrees = fminf(end_angle - start_angle, 360.0f);
    const float extent = outer_radius + 1.0f;
    const float rect[4] = {
        center.x - extent,
        center.y - extent,
        extent * 2.0f,
        extent * 2.0f
    };
    const float params[4] = {
        inner,
        outer_radius,
        start_angle * kDegToRad,
        fminf(span_degrees * kDegToRad, kTwoPi)
    };
    float color_values[4];
    color_vec4(color, color_values);

    SetShaderValue(st.shader, st.rect_loc, rect, SHADER_UNIFORM_VEC4);
    SetShaderValue(st.shader, st.params_loc, params, SHADER_UNIFORM_VEC4);
    SetShaderValue(st.shader, st.color_loc, color_values,
                   SHADER_UNIFORM_VEC4);
    BeginShaderMode(st.shader);
    DrawRectangleRec(
        Rectangle { rect[0], rect[1], rect[2], rect[3] }, WHITE);
    EndShaderMode();
}

}
