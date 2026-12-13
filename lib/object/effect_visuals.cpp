#include "object/effect_visuals.hpp"

#include <rlgl.h>

#include "utils/material_manager.hpp"
#include "utils/shader_manager.hpp"

namespace {

projectile_visual g_projectile;
beam_visual g_beam;
bool g_projectile_built = false;
bool g_beam_built = false;

Mesh make_glow_quad() {
    Mesh mesh = { 0 };
    mesh.vertexCount = 4;
    mesh.triangleCount = 2;
    mesh.vertices = static_cast<float*>(MemAlloc(mesh.vertexCount * 3 * sizeof(float)));
    mesh.normals = static_cast<float*>(MemAlloc(mesh.vertexCount * 3 * sizeof(float)));
    mesh.texcoords = static_cast<float*>(MemAlloc(mesh.vertexCount * 2 * sizeof(float)));
    mesh.indices = static_cast<unsigned short*>(MemAlloc(6 * sizeof(unsigned short)));

    const float pos[4][3] = { { -1.0f, -1.0f, 0.0f }, { 1.0f, -1.0f, 0.0f },
                              { 1.0f, 1.0f, 0.0f }, { -1.0f, 1.0f, 0.0f } };
    const float uv[4][2] = { { 0.0f, 0.0f }, { 1.0f, 0.0f }, { 1.0f, 1.0f }, { 0.0f, 1.0f } };
    const unsigned short idx[6] = { 0, 1, 2, 0, 2, 3 };

    for (int i = 0; i < 4; i++) {
        mesh.vertices[i * 3 + 0] = pos[i][0];
        mesh.vertices[i * 3 + 1] = pos[i][1];
        mesh.vertices[i * 3 + 2] = pos[i][2];
        mesh.normals[i * 3 + 0] = 0.0f;
        mesh.normals[i * 3 + 1] = 0.0f;
        mesh.normals[i * 3 + 2] = 1.0f;
        mesh.texcoords[i * 2 + 0] = uv[i][0];
        mesh.texcoords[i * 2 + 1] = uv[i][1];
    }
    for (int i = 0; i < 6; i++) {
        mesh.indices[i] = idx[i];
    }

    UploadMesh(&mesh, false);
    return mesh;
}

}

const projectile_visual& effect_visuals::projectile() {
    if (g_projectile_built) {
        return g_projectile;
    }
    g_projectile_built = true;

    const load_result res = shader_manager::instance().load(
        "projectile.vs", "projectile.fs");
    g_projectile.shader = res.shader;
    g_projectile.ready = res.success;
    if (!g_projectile.ready) {
        TraceLog(LOG_FATAL, "projectile: Failed to load shader");
        return g_projectile;
    }

    g_projectile.loc_color = GetShaderLocation(g_projectile.shader, "color");
    g_projectile.loc_intensity = GetShaderLocation(g_projectile.shader, "intensity");
    g_projectile.loc_core_frac = GetShaderLocation(g_projectile.shader, "coreFrac");
    g_projectile.loc_streak_axis = GetShaderLocation(g_projectile.shader, "streakAxis");
    g_projectile.loc_side_axis = GetShaderLocation(g_projectile.shader, "sideAxis");
    g_projectile.loc_half_length = GetShaderLocation(g_projectile.shader, "halfLength");
    g_projectile.loc_half_width = GetShaderLocation(g_projectile.shader, "halfWidth");
    g_projectile.loc_position = GetShaderLocation(g_projectile.shader, "projPosition");
    g_projectile.loc_age = GetShaderLocation(g_projectile.shader, "projAge");
    g_projectile.loc_lifetime = GetShaderLocation(g_projectile.shader, "projLifetime");

    g_projectile.mesh = make_glow_quad();
    g_projectile.material = LoadMaterialDefault();
    g_projectile.material.shader = g_projectile.shader;
    return g_projectile;
}

const beam_visual& effect_visuals::beam() {
    if (g_beam_built) {
        return g_beam;
    }
    g_beam_built = true;

    const load_result res = shader_manager::instance().load(
        "laser_beam.vs", "laser_beam.fs");
    g_beam.shader = res.shader;
    g_beam.ready = res.success;
    if (!g_beam.ready) {
        TraceLog(LOG_FATAL, "laser_beam: Failed to load shader");
        return g_beam;
    }

    g_beam.loc_color = GetShaderLocation(g_beam.shader, "color");
    g_beam.loc_intensity = GetShaderLocation(g_beam.shader, "intensity");
    g_beam.loc_pulse = GetShaderLocation(g_beam.shader, "pulse");
    return g_beam;
}

void effect_visuals::unload() {
    if (g_projectile_built && g_projectile.ready) {
        safe_unload_material(g_projectile.material);
        UnloadMesh(g_projectile.mesh);
    }
    g_projectile = projectile_visual {};
    g_beam = beam_visual {};
    g_projectile_built = false;
    g_beam_built = false;
}
