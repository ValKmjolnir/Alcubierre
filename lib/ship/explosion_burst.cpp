#include "ship/explosion_burst.hpp"

#include <raymath.h>
#include <rlgl.h>

#include <cmath>

#include "camera.hpp"
#include "utils/material_manager.hpp"
#include "utils/shader_manager.hpp"

namespace {

float hash01(unsigned int x) {
    x ^= x >> 16;
    x *= 0x7feb352dU;
    x ^= x >> 15;
    x *= 0x846ca68bU;
    x ^= x >> 16;
    return static_cast<float>(x & 0x00ffffffU) / static_cast<float>(0x00ffffff);
}

Mesh make_quad() {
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

} // namespace

explosion_burst::explosion_burst() {
    auto result = shader_manager::instance().load("explosion.vs", "explosion.fs");
    shader_ = result.shader;
    loaded_ = result.success;
    if (!loaded_) {
        return;
    }

    mesh_ = make_quad();
    material_ = LoadMaterialDefault();
    material_.shader = shader_;

    loc_position_ = GetShaderLocation(shader_, "projPosition");
    loc_plane_u_ = GetShaderLocation(shader_, "planeU");
    loc_plane_v_ = GetShaderLocation(shader_, "planeV");
    loc_radius_ = GetShaderLocation(shader_, "radius");
    loc_progress_ = GetShaderLocation(shader_, "progress");
    loc_seed_ = GetShaderLocation(shader_, "seed");
    loc_intensity_ = GetShaderLocation(shader_, "intensity");
}

explosion_burst::~explosion_burst() {
    if (!loaded_) {
        return;
    }
    safe_unload_material(material_);
    UnloadMesh(mesh_);
}

void explosion_burst::draw(const camera_3d& cam, const Vector3& center, float radius,
                           float progress, unsigned int seed) const {
    if (!loaded_) {
        return;
    }

    const Vector3 forward = cam.forward();

    // Each detonation gets its own ring plane. The normal is kept at least
    // ~15 degrees away from edge-on so the ring never degenerates to a line.
    const float z = hash01(seed * 3u + 1u) * 2.0f - 1.0f;
    const float phi = hash01(seed * 3u + 2u) * 2.0f * PI;
    const float radial = sqrtf(fmaxf(1.0f - z * z, 0.0f));
    Vector3 normal { radial * cosf(phi), z, radial * sinf(phi) };
    if (Vector3DotProduct(normal, forward) > 0.0f) {
        normal = Vector3Negate(normal);
    }
    const float facing = -Vector3DotProduct(normal, forward);
    if (facing < 0.25f) {
        normal = Vector3Normalize(Vector3Subtract(
            normal, Vector3Scale(forward, 0.25f - facing)));
    }

    const Vector3 plane_u = Vector3Normalize(Vector3CrossProduct(forward, normal));
    const Vector3 plane_v = Vector3CrossProduct(normal, plane_u);

    const float position[3] = { center.x, center.y, center.z };
    const float u_vec[3] = { plane_u.x, plane_u.y, plane_u.z };
    const float v_vec[3] = { plane_v.x, plane_v.y, plane_v.z };
    const float seed_value = static_cast<float>(seed % 977u) * 0.37f;
    const float strength = 1.7f;

    SetShaderValue(shader_, loc_position_, position, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, loc_plane_u_, u_vec, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, loc_plane_v_, v_vec, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, loc_radius_, &radius, SHADER_UNIFORM_FLOAT);
    SetShaderValue(shader_, loc_progress_, &progress, SHADER_UNIFORM_FLOAT);
    SetShaderValue(shader_, loc_seed_, &seed_value, SHADER_UNIFORM_FLOAT);
    SetShaderValue(shader_, loc_intensity_, &strength, SHADER_UNIFORM_FLOAT);

    rlDisableDepthMask();
    BeginBlendMode(BLEND_ALPHA_PREMULTIPLY);
    DrawMesh(mesh_, material_, MatrixIdentity());
    EndBlendMode();
    rlEnableDepthMask();
}
