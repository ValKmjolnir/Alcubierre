#include "ui/sdf_stroke.hpp"

#include <raymath.h>
#include <rlgl.h>

#include <algorithm>
#include <cmath>

#include "utils/shader_manager.hpp"

namespace {

constexpr float kAaPadding = 1.5f;

struct stroke_state {
    Shader shader {};
    bool loaded = false;
    bool attempted = false;
};

stroke_state& state() {
    static stroke_state current;
    if (!current.attempted) {
        current.attempted = true;
        auto res = shader_manager::instance().load(
            "sdf_stroke.vs", "sdf_stroke.fs");
        current.shader = res.shader;
        current.loaded = res.success;
        if (!current.loaded) {
            TraceLog(LOG_WARNING, "SDF stroke shaders failed to load");
        }
    }
    return current;
}

void emit_vertex(const Vector2& p, float u, const Color& color) {
    rlColor4ub(color.r, color.g, color.b, color.a);
    rlTexCoord2f(u, 0.0f);
    rlVertex2f(p.x, p.y);
}

}

namespace sdf_stroke {

void draw(const std::vector<stroke>& strokes, float thickness) {
    if (strokes.empty() || thickness <= 0.0f) {
        return;
    }
    stroke_state& st = state();
    if (!st.loaded) {
        for (const stroke& item : strokes) {
            for (size_t i = 1; i < item.points.size(); i++) {
                DrawLineEx(item.points[i - 1], item.points[i],
                           thickness, item.color);
            }
        }
        return;
    }

    const float half = thickness * 0.5f;
    const float extent = half + kAaPadding;
    const float uv_extent = extent / half;
    BeginShaderMode(st.shader);
    rlBegin(RL_TRIANGLES);
    for (const stroke& item : strokes) {
        const std::vector<Vector2>& pts = item.points;
        if (pts.size() < 2) {
            continue;
        }
        std::vector<Vector2> normals(pts.size());
        for (size_t i = 0; i < pts.size(); i++) {
            Vector2 dir;
            if (i == 0) {
                dir = Vector2Subtract(pts[1], pts[0]);
            } else if (i + 1 == pts.size()) {
                dir = Vector2Subtract(pts[i], pts[i - 1]);
            } else {
                dir = Vector2Subtract(pts[i + 1], pts[i - 1]);
            }
            if (Vector2Length(dir) < 1e-5f) {
                dir = i > 0 ? Vector2Subtract(pts[i], pts[i - 1])
                            : Vector2 { 1.0f, 0.0f };
            }
            dir = Vector2Normalize(dir);
            normals[i] = Vector2 { -dir.y, dir.x };
        }
        for (size_t i = 0; i + 1 < pts.size(); i++) {
            const Vector2 p0 = pts[i];
            const Vector2 p1 = pts[i + 1];
            if (Vector2Distance(p0, p1) < 0.01f) {
                continue;
            }
            const Vector2 n0 = normals[i];
            const Vector2 n1 = normals[i + 1];
            const Vector2 l0 = Vector2Add(
                p0, Vector2Scale(n0, extent));
            const Vector2 r0 = Vector2Subtract(
                p0, Vector2Scale(n0, extent));
            const Vector2 l1 = Vector2Add(
                p1, Vector2Scale(n1, extent));
            const Vector2 r1 = Vector2Subtract(
                p1, Vector2Scale(n1, extent));

            emit_vertex(l0, uv_extent, item.color);
            emit_vertex(r1, -uv_extent, item.color);
            emit_vertex(r0, -uv_extent, item.color);

            emit_vertex(l0, uv_extent, item.color);
            emit_vertex(l1, uv_extent, item.color);
            emit_vertex(r1, -uv_extent, item.color);
        }
    }
    rlEnd();
    EndShaderMode();
}

}
