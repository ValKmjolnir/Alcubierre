#include "ship/explosion_burst.hpp"

#include <raymath.h>
#include <rlgl.h>

#include <cmath>

#include "camera.hpp"
#include "utils/material_manager.hpp"
#include "utils/shader_manager.hpp"

namespace {

constexpr int kAtlasTiles = 8;
constexpr int kAtlasFrames = kAtlasTiles * kAtlasTiles;

float hash01(unsigned int x) {
    x ^= x >> 16;
    x *= 0x7feb352dU;
    x ^= x >> 15;
    x *= 0x846ca68bU;
    x ^= x >> 16;
    return static_cast<float>(x & 0x00ffffffU) / static_cast<float>(0x00ffffff);
}

Texture2D& fire_atlas() {
    static Texture2D texture = {};
    static bool tried = false;
    if (!tried) {
        tried = true;
        texture = LoadTexture("assets/vfx/explosion_fire_volume_256.png");
        if (texture.id == 0) {
            texture = LoadTexture("assets/vfx/explosion_fire.png");
        }
        if (texture.id > 0) {
            SetTextureFilter(texture, TEXTURE_FILTER_BILINEAR);
        }
    }
    return texture;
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
    mesh_ = make_quad();

    auto ring = shader_manager::instance().load("explosion.vs", "explosion.fs");
    shader_ = ring.shader;
    loaded_ = ring.success;
    if (loaded_) {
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

    auto fire = shader_manager::instance().load("fireball.vs", "fireball.fs");
    fire_shader_ = fire.shader;
    fire_loaded_ = fire.success;
    if (fire_loaded_) {
        Texture2D& atlas = fire_atlas();
        if (atlas.id > 0) {
            fire_material_ = LoadMaterialDefault();
            fire_material_.shader = fire_shader_;
            fire_material_.maps[MATERIAL_MAP_DIFFUSE].texture = atlas;

            loc_fire_position_ = GetShaderLocation(fire_shader_, "projPosition");
            loc_fire_plane_u_ = GetShaderLocation(fire_shader_, "planeU");
            loc_fire_plane_v_ = GetShaderLocation(fire_shader_, "planeV");
            loc_fire_radius_ = GetShaderLocation(fire_shader_, "radius");
            loc_fire_frame_ = GetShaderLocation(fire_shader_, "frame");
            loc_fire_frames_ = GetShaderLocation(fire_shader_, "frames");
            loc_fire_tiles_ = GetShaderLocation(fire_shader_, "tiles");
            loc_fire_inset_ = GetShaderLocation(fire_shader_, "inset");
            loc_fire_intensity_ = GetShaderLocation(fire_shader_, "intensity");
            loc_fire_opacity_ = GetShaderLocation(fire_shader_, "opacity");

            const float tiles = static_cast<float>(kAtlasTiles);
            const float tile_px = static_cast<float>(atlas.width) / tiles;
            const float inset = 1.0f / tile_px;
            SetShaderValue(fire_shader_, loc_fire_tiles_, &tiles, SHADER_UNIFORM_FLOAT);
            SetShaderValue(fire_shader_, loc_fire_inset_, &inset, SHADER_UNIFORM_FLOAT);
        } else {
            fire_loaded_ = false;
        }
    }
}

explosion_burst::~explosion_burst() {
    if (fire_loaded_) {
        fire_material_.maps[MATERIAL_MAP_DIFFUSE].texture = Texture2D { 0 };
        safe_unload_material(fire_material_);
    }
    if (loaded_) {
        safe_unload_material(material_);
    }
    if (mesh_.vertexCount > 0) {
        UnloadMesh(mesh_);
    }
}

void explosion_burst::draw(const camera_3d& cam, const Vector3& center, float radius,
                           float progress, unsigned int seed) const {
    const Vector3 forward = cam.forward();

    // Every layer of one detonation shares the same random plane, so the
    // fireball and the shockwave ring never read as two different discs.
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

    if (fire_loaded_) {
        const float fire_radius = radius * 1.60f;
        const float frame = progress * static_cast<float>(kAtlasFrames - 1);
        const float frames = static_cast<float>(kAtlasFrames);
        const float fire_intensity = 1.30f;
        const float fire_opacity = 0.80f;

        SetShaderValue(fire_shader_, loc_fire_position_, position, SHADER_UNIFORM_VEC3);
        SetShaderValue(fire_shader_, loc_fire_plane_u_, u_vec, SHADER_UNIFORM_VEC3);
        SetShaderValue(fire_shader_, loc_fire_plane_v_, v_vec, SHADER_UNIFORM_VEC3);
        SetShaderValue(fire_shader_, loc_fire_radius_, &fire_radius, SHADER_UNIFORM_FLOAT);
        SetShaderValue(fire_shader_, loc_fire_frame_, &frame, SHADER_UNIFORM_FLOAT);
        SetShaderValue(fire_shader_, loc_fire_frames_, &frames, SHADER_UNIFORM_FLOAT);
        SetShaderValue(fire_shader_, loc_fire_intensity_, &fire_intensity, SHADER_UNIFORM_FLOAT);
        SetShaderValue(fire_shader_, loc_fire_opacity_, &fire_opacity, SHADER_UNIFORM_FLOAT);

        rlDisableDepthMask();
        BeginBlendMode(BLEND_ALPHA_PREMULTIPLY);
        DrawMesh(mesh_, fire_material_, MatrixIdentity());
        EndBlendMode();
        rlEnableDepthMask();
    }

    if (!loaded_) {
        return;
    }

    const float seed_value = static_cast<float>(seed % 977u) * 0.37f;
    const float strength = 1.7f;
    const float ring_radius = radius * 1.25f;

    SetShaderValue(shader_, loc_position_, position, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, loc_plane_u_, u_vec, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, loc_plane_v_, v_vec, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, loc_radius_, &ring_radius, SHADER_UNIFORM_FLOAT);
    SetShaderValue(shader_, loc_progress_, &progress, SHADER_UNIFORM_FLOAT);
    SetShaderValue(shader_, loc_seed_, &seed_value, SHADER_UNIFORM_FLOAT);
    SetShaderValue(shader_, loc_intensity_, &strength, SHADER_UNIFORM_FLOAT);

    rlDisableDepthMask();
    BeginBlendMode(BLEND_ALPHA_PREMULTIPLY);
    DrawMesh(mesh_, material_, MatrixIdentity());
    EndBlendMode();
    rlEnableDepthMask();
}
