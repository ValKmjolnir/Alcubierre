#include "object/black_hole.hpp"

#include <rlgl.h>

#include <algorithm>
#include <cmath>

#include "rendering/skybox.hpp"
#include "utils/game_config.hpp"
#include "utils/shader_manager.hpp"

namespace {

constexpr float kDrawDistance = 20000.0f;
constexpr int kSkyboxTextureUnit = 1;
constexpr float kDiskInclinationDeg = 80.0f;

// Build the disk normal from the view direction so the accretion disk always
// reads as an open ellipse instead of collapsing to a line as the player turns.
Vector3 disk_normal_for(const Vector3& direction) {
    const Vector3 world_up { 0.0f, 1.0f, 0.0f };
    Vector3 tangent = Vector3Subtract(
        world_up, Vector3Scale(direction, Vector3DotProduct(world_up, direction)));
    if (Vector3Length(tangent) < 0.001f) {
        tangent = Vector3 { 1.0f, 0.0f, 0.0f };
    }
    tangent = Vector3Normalize(tangent);

    const float c = cosf(kDiskInclinationDeg * DEG2RAD);
    const float s = sinf(kDiskInclinationDeg * DEG2RAD);
    return Vector3Normalize(Vector3Subtract(
        Vector3Scale(direction, c), Vector3Scale(tangent, s)));
}

Mesh make_blit_mesh() {
    Mesh mesh {};
    mesh.vertexCount = 4;
    mesh.triangleCount = 2;
    mesh.vertices = static_cast<float*>(MemAlloc(sizeof(float) * 3 * 4));
    mesh.normals = static_cast<float*>(MemAlloc(sizeof(float) * 3 * 4));
    mesh.texcoords = static_cast<float*>(MemAlloc(sizeof(float) * 2 * 4));
    mesh.indices = static_cast<unsigned short*>(MemAlloc(sizeof(unsigned short) * 6));
    const float positions[4][3] = {
        { -1.0f, -1.0f, 0.0f },
        { 1.0f, -1.0f, 0.0f },
        { 1.0f, 1.0f, 0.0f },
        { -1.0f, 1.0f, 0.0f },
    };
    const float texcoords[4][2] = {
        { 0.0f, 0.0f },
        { 1.0f, 0.0f },
        { 1.0f, 1.0f },
        { 0.0f, 1.0f },
    };
    for (int i = 0; i < 4; i++) {
        mesh.vertices[i * 3 + 0] = positions[i][0];
        mesh.vertices[i * 3 + 1] = positions[i][1];
        mesh.vertices[i * 3 + 2] = positions[i][2];
        mesh.normals[i * 3 + 0] = 0.0f;
        mesh.normals[i * 3 + 1] = 0.0f;
        mesh.normals[i * 3 + 2] = 1.0f;
        mesh.texcoords[i * 2 + 0] = texcoords[i][0];
        mesh.texcoords[i * 2 + 1] = texcoords[i][1];
    }
    mesh.indices[0] = 0;
    mesh.indices[1] = 1;
    mesh.indices[2] = 2;
    mesh.indices[3] = 0;
    mesh.indices[4] = 2;
    mesh.indices[5] = 3;
    UploadMesh(&mesh, false);
    return mesh;
}

}

black_hole_render_quality black_hole_quality_for_config() {
    const int level = game_config::singleton().get_black_hole_quality();
    switch (level) {
    case 2:
        return black_hole_render_quality { 2, 24, 2, 0.5f };
    case 3:
        return black_hole_render_quality { 3, 32, 3, 0.75f };
    default:
        return black_hole_render_quality { 4, 40, 3, 1.0f };
    }
}

black_hole::black_hole(const Vector3& direction)
    : directional_light(
        Vector3Negate(Vector3Normalize(direction)),
        { 1.0f, 0.62f, 0.34f },
        3.0f)
    , object()
    , sky_direction_(Vector3Normalize(direction))
    , disk_normal_(disk_normal_for(Vector3Normalize(direction))) {
    auto shader_res = shader_manager::instance().load_with_includes("black_hole.vs", "black_hole.fs");
    shader_ = shader_res.shader;

    Image blank = GenImageColor(1, 1, WHITE);
    blank_ = LoadTextureFromImage(blank);
    UnloadImage(blank);

    loc_camera_pos_ = GetShaderLocation(shader_, "cameraPos");
    loc_hole_dir_ = GetShaderLocation(shader_, "holeDir");
    loc_disk_normal_ = GetShaderLocation(shader_, "diskNormal");
    loc_disk_tint_ = GetShaderLocation(shader_, "diskTint");
    loc_shadow_angle_ = GetShaderLocation(shader_, "shadowAngle");
    loc_quad_half_angle_ = GetShaderLocation(shader_, "quadHalfAngle");
    loc_time_ = GetShaderLocation(shader_, "time");
    loc_skybox_ = GetShaderLocation(shader_, "skybox");
    loc_opacity_ = GetShaderLocation(shader_, "opacity");
    loc_velocity_ = GetShaderLocation(shader_, "velocity");
    loc_sub_steps_ = GetShaderLocation(shader_, "subSteps");
    loc_max_steps_ = GetShaderLocation(shader_, "maxSteps");
    loc_slab_samples_ = GetShaderLocation(shader_, "slabSamples");
}

black_hole::~black_hole() {
    if (prepass_rt_.id > 0) {
        UnloadRenderTexture(prepass_rt_);
    }
    if (blit_ready_ && blit_mesh_.vertexCount > 0) {
        UnloadMesh(blit_mesh_);
    }
    if (blank_.id > 0) {
        UnloadTexture(blank_);
    }
}

void black_hole::set_preview_scale(float scale) {
    preview_scale_ = Clamp(scale, 0.0f, 1.0f);
}

void black_hole::set_sky_direction(const Vector3& direction) {
    sky_direction_ = Vector3Normalize(direction);
    disk_normal_ = disk_normal_for(sky_direction_);
    directional_light::set_direction(Vector3Negate(sky_direction_));
}

void black_hole::set_sky_velocity(const Vector3& velocity) {
    sky_velocity_ = velocity;
}

void black_hole::ensure_blit_resources() {
    if (blit_ready_) {
        return;
    }
    auto result = shader_manager::instance().load(
        "black_hole_blit.vs", "black_hole_blit.fs");
    blit_shader_ = result.shader;
    if (!result.success) {
        return;
    }
    blit_mesh_ = make_blit_mesh();
    blit_material_ = {};
    blit_material_.shader = blit_shader_;
    blit_material_.maps = blit_maps_;
    blit_ready_ = blit_mesh_.vertexCount > 0;
}

void black_hole::render_prepass(const camera_3d& cam, int width, int height,
                                float clip_near, float clip_far, int max_steps,
                                int sub_steps, int slab_samples) {
    prepass_active_ = false;
    if (!visible() || shader_.id == 0 || blank_.id == 0
        || preview_scale_ <= 0.001f || width < 1 || height < 1) {
        return;
    }
    ensure_blit_resources();
    if (!blit_ready_) {
        return;
    }
    if (prepass_rt_.id == 0 || prepass_width_ != width
        || prepass_height_ != height) {
        if (prepass_rt_.id > 0) {
            UnloadRenderTexture(prepass_rt_);
        }
        prepass_rt_ = LoadRenderTexture(width, height);
        prepass_width_ = width;
        prepass_height_ = height;
        SetTextureFilter(prepass_rt_.texture, TEXTURE_FILTER_BILINEAR);
        SetTextureWrap(prepass_rt_.texture, TEXTURE_WRAP_CLAMP);
    }

    BeginTextureMode(prepass_rt_);
    ClearBackground(Color { 0, 0, 0, 0 });
    BeginMode3D(cam.get_camera());
    const double aspect = static_cast<double>(width)
        / static_cast<double>(height);
    rlSetMatrixProjection(MatrixPerspective(
        static_cast<double>(cam.fovy()) * DEG2RAD, aspect,
        static_cast<double>(clip_near), static_cast<double>(clip_far)));
    draw_hole(cam, max_steps, sub_steps, slab_samples);
    EndMode3D();
    EndTextureMode();
    prepass_active_ = true;
}

void black_hole::draw_prepass_overlay() const {
    if (!prepass_active_ || !blit_ready_ || prepass_rt_.id == 0) {
        return;
    }
    Material material = blit_material_;
    MaterialMap maps[8] {};
    for (int i = 0; i < 8; i++) {
        maps[i] = blit_maps_[i];
    }
    maps[MATERIAL_MAP_DIFFUSE].texture = prepass_rt_.texture;
    material.maps = maps;

    Matrix identity {};
    identity.m0 = 1.0f;
    identity.m5 = 1.0f;
    identity.m10 = 1.0f;
    identity.m15 = 1.0f;

    rlDisableDepthTest();
    rlDisableDepthMask();
    BeginBlendMode(BLEND_ALPHA);
    DrawMesh(blit_mesh_, material, identity);
    EndBlendMode();
    rlEnableDepthMask();
    rlEnableDepthTest();
    rlDrawRenderBatchActive();
}

void black_hole::draw(const camera_3d& cam, int window_height) const {
    (void)window_height;

    if (prepass_active_) {
        return;
    }
    if (shader_.id == 0 || blank_.id == 0 || preview_scale_ <= 0.001f) {
        return;
    }
    const black_hole_render_quality quality = black_hole_quality_for_config();
    draw_hole(cam, quality.max_steps, quality.sub_steps,
              quality.slab_samples);
}

void black_hole::draw_hole(const camera_3d& cam, int max_steps,
                           int sub_steps_limit, int slab_samples_limit) const {
    const Vector3 anchor = Vector3Add(
        cam.position(), Vector3Scale(sky_direction_, kDrawDistance));
    const float size = 2.0f * kDrawDistance * tanf(quad_half_angle_);

    const Vector3 cam_pos = cam.position();
    const float camera_pos[3] = { cam_pos.x, cam_pos.y, cam_pos.z };
    const float hole_dir[3] = {
        sky_direction_.x, sky_direction_.y, sky_direction_.z
    };
    const float disk_normal[3] = {
        disk_normal_.x, disk_normal_.y, disk_normal_.z
    };
    const Vector3 tint = color();
    const float disk_tint[3] = { tint.x, tint.y, tint.z };
    const float elapsed = static_cast<float>(GetTime());
    const int skybox_unit = kSkyboxTextureUnit;
    const float velocity[3] = {
        sky_velocity_.x, sky_velocity_.y, sky_velocity_.z
    };
    SetShaderValue(shader_, loc_camera_pos_, camera_pos, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, loc_hole_dir_, hole_dir, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, loc_disk_normal_, disk_normal, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, loc_disk_tint_, disk_tint, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, loc_shadow_angle_, &shadow_angle_, SHADER_UNIFORM_FLOAT);
    SetShaderValue(shader_, loc_quad_half_angle_, &quad_half_angle_,
                   SHADER_UNIFORM_FLOAT);
    SetShaderValue(shader_, loc_time_, &elapsed, SHADER_UNIFORM_FLOAT);
    SetShaderValue(shader_, loc_skybox_, &skybox_unit, SHADER_UNIFORM_INT);
    SetShaderValue(shader_, loc_opacity_, &preview_scale_, SHADER_UNIFORM_FLOAT);
    SetShaderValue(shader_, loc_velocity_, velocity, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, loc_sub_steps_, &sub_steps_limit, SHADER_UNIFORM_INT);
    SetShaderValue(shader_, loc_max_steps_, &max_steps, SHADER_UNIFORM_INT);
    SetShaderValue(shader_, loc_slab_samples_, &slab_samples_limit,
                   SHADER_UNIFORM_INT);

    rlDisableDepthMask();

    BeginShaderMode(shader_);
    rlActiveTextureSlot(kSkyboxTextureUnit);
    rlEnableTextureCubemap(skybox::shared_cubemap().id);
    rlActiveTextureSlot(0);
    DrawBillboard(cam.get_camera(), blank_, anchor, size, WHITE);
    EndShaderMode();

    rlActiveTextureSlot(kSkyboxTextureUnit);
    rlDisableTextureCubemap();
    rlActiveTextureSlot(0);

    rlDrawRenderBatchActive();
    rlEnableDepthMask();
    rlEnableDepthTest();
}
