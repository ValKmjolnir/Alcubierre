#include "object/planet.hpp"

#include <raymath.h>
#include <rlgl.h>

#include <cmath>

#include "utils/shader_manager.hpp"

namespace {

constexpr float kWarpRetreatDistanceFactor = 0.8f;
constexpr float kWarpRetreatHideThreshold = 0.999f;
constexpr int kRingSegments = 192;

Vector3 to_unit_color(const Color& color) {
    return Vector3 {
        color.r / 255.0f,
        color.g / 255.0f,
        color.b / 255.0f
    };
}

Mesh make_ring_mesh(float inner_radius, float outer_radius) {
    Mesh mesh {};
    const int vertex_count = (kRingSegments + 1) * 2;
    mesh.vertexCount = vertex_count;
    mesh.triangleCount = kRingSegments * 2;
    mesh.vertices = static_cast<float*>(
        MemAlloc(sizeof(float) * 3 * vertex_count));
    mesh.normals = static_cast<float*>(
        MemAlloc(sizeof(float) * 3 * vertex_count));
    mesh.texcoords = static_cast<float*>(
        MemAlloc(sizeof(float) * 2 * vertex_count));
    mesh.indices = static_cast<unsigned short*>(
        MemAlloc(sizeof(unsigned short) * 6 * kRingSegments));

    for (int i = 0; i <= kRingSegments; i++) {
        const float angle = 2.0f * PI * float(i) / float(kRingSegments);
        const float c = cosf(angle);
        const float s = sinf(angle);
        for (int ring = 0; ring < 2; ring++) {
            const int vi = i * 2 + ring;
            const float radius = ring == 0 ? inner_radius : outer_radius;
            mesh.vertices[vi * 3 + 0] = c * radius;
            mesh.vertices[vi * 3 + 1] = s * radius;
            mesh.vertices[vi * 3 + 2] = 0.0f;
            mesh.normals[vi * 3 + 0] = 0.0f;
            mesh.normals[vi * 3 + 1] = 0.0f;
            mesh.normals[vi * 3 + 2] = 1.0f;
            mesh.texcoords[vi * 2 + 0] = float(ring);
            mesh.texcoords[vi * 2 + 1] = float(i) / float(kRingSegments);
        }
    }

    int index = 0;
    for (int i = 0; i < kRingSegments; i++) {
        const unsigned short a = static_cast<unsigned short>(i * 2);
        const unsigned short b = static_cast<unsigned short>((i + 1) * 2);
        const unsigned short c = static_cast<unsigned short>(i * 2 + 1);
        const unsigned short d = static_cast<unsigned short>((i + 1) * 2 + 1);
        mesh.indices[index++] = a;
        mesh.indices[index++] = b;
        mesh.indices[index++] = c;
        mesh.indices[index++] = b;
        mesh.indices[index++] = d;
        mesh.indices[index++] = c;
    }

    UploadMesh(&mesh, false);
    return mesh;
}

Mesh make_atmo_ring_mesh() {
    constexpr int kSegments = 128;
    constexpr float kInner = 0.965f;
    constexpr float kOuter = 1.05f;
    Mesh mesh {};
    const int vertex_count = (kSegments + 1) * 2;
    mesh.vertexCount = vertex_count;
    mesh.triangleCount = kSegments * 2;
    mesh.vertices = static_cast<float*>(
        MemAlloc(sizeof(float) * 3 * vertex_count));
    mesh.normals = static_cast<float*>(
        MemAlloc(sizeof(float) * 3 * vertex_count));
    mesh.texcoords = static_cast<float*>(
        MemAlloc(sizeof(float) * 2 * vertex_count));
    mesh.indices = static_cast<unsigned short*>(
        MemAlloc(sizeof(unsigned short) * 6 * kSegments));

    for (int i = 0; i <= kSegments; i++) {
        const float angle = 2.0f * PI * float(i) / float(kSegments);
        const float c = cosf(angle);
        const float s = sinf(angle);
        for (int ring = 0; ring < 2; ring++) {
            const int vi = i * 2 + ring;
            const float r = ring == 0 ? kInner : kOuter;
            mesh.vertices[vi * 3 + 0] = c * r;
            mesh.vertices[vi * 3 + 1] = s * r;
            mesh.vertices[vi * 3 + 2] = 0.0f;
            mesh.normals[vi * 3 + 0] = 0.0f;
            mesh.normals[vi * 3 + 1] = 0.0f;
            mesh.normals[vi * 3 + 2] = 1.0f;
            mesh.texcoords[vi * 2 + 0] = 0.0f;
            mesh.texcoords[vi * 2 + 1] = 0.0f;
        }
    }

    int index = 0;
    for (int i = 0; i < kSegments; i++) {
        const unsigned short a = static_cast<unsigned short>(i * 2);
        const unsigned short b = static_cast<unsigned short>((i + 1) * 2);
        const unsigned short c = static_cast<unsigned short>(i * 2 + 1);
        const unsigned short d = static_cast<unsigned short>((i + 1) * 2 + 1);
        mesh.indices[index++] = a;
        mesh.indices[index++] = b;
        mesh.indices[index++] = c;
        mesh.indices[index++] = b;
        mesh.indices[index++] = d;
        mesh.indices[index++] = c;
    }

    UploadMesh(&mesh, false);
    return mesh;
}

} // namespace

planet::planet(const Vector3& position, const Vector3& sun_direction, float radius,
               const planet_style& style)
    : position_(position)
    , sun_direction_(Vector3Normalize(sun_direction))
    , radius_(radius)
    , albedo_(to_unit_color(style.albedo))
    , sun_color_(to_unit_color(style.sun_color))
    , rim_strength_(style.rim_strength)
    , atmosphere_extent_(style.atmosphere_extent)
    , atmosphere_scale_height_(style.atmosphere_scale_height)
    , atmosphere_glow_(style.atmosphere_glow)
    , day_seconds_(style.day_seconds)
    , axial_tilt_degrees_(style.axial_tilt_degrees)
    , ring_inner_radius_(style.ring_inner_radius)
    , ring_outer_radius_(style.ring_outer_radius)
    , ring_color_(to_unit_color(style.ring_color)) {
    if (style.atmosphere.a == 0) {
        atmosphere_color_ = Vector3Lerp(
            albedo_, Vector3 { 1.0f, 1.0f, 1.0f }, 0.55f);
    } else {
        atmosphere_color_ = to_unit_color(style.atmosphere);
    }

    if (style.texture != nullptr) {
        texture_ = LoadTexture(style.texture);
    }

    if (texture_.id == 0) {
        Image white = GenImageColor(1, 1, WHITE);
        texture_ = LoadTextureFromImage(white);
        UnloadImage(white);
    }

    GenTextureMipmaps(&texture_);
    SetTextureFilter(texture_, TEXTURE_FILTER_TRILINEAR);

    mesh_ = GenMeshSphere(radius_, 64, 128);

    auto atmo = shader_manager::instance().load(
        "planet_atmosphere.vs", "planet_atmosphere.fs");
    atmo_shader_ = atmo.shader;
    atmo_loaded_ = atmo.success;
    if (atmo_loaded_) {
        atmo_mesh_ = make_atmo_ring_mesh();
        atmo_mesh_ready_ = true;
        atmo_material_ = {};
        atmo_material_.shader = atmo_shader_;
        atmo_material_.maps = atmo_maps_;
        loc_atmo_atmosphere_color_ =
            GetShaderLocation(atmo_shader_, "atmosphereColor");
        loc_atmo_sun_direction_ =
            GetShaderLocation(atmo_shader_, "sunDirection");
        loc_atmo_camera_position_ =
            GetShaderLocation(atmo_shader_, "cameraPosition");
        loc_atmo_planet_center_ =
            GetShaderLocation(atmo_shader_, "planetCenter");
        loc_atmo_planet_radius_ =
            GetShaderLocation(atmo_shader_, "planetRadius");
        loc_atmo_scale_height_ =
            GetShaderLocation(atmo_shader_, "scaleHeight");
        loc_atmo_intensity_ = GetShaderLocation(atmo_shader_, "intensity");
    }

    auto result = shader_manager::instance().load("planet.vs", "planet.fs");
    shader_ = result.shader;
    loaded_ = result.success;

    if (!loaded_) {
        return;
    }

    material_ = {};
    material_.shader = shader_;
    material_.maps = maps_;
    maps_[MATERIAL_MAP_DIFFUSE].texture = texture_;

    loc_sun_direction_ = GetShaderLocation(shader_, "sunDirection");
    loc_sun_color_ = GetShaderLocation(shader_, "sunColor");
    loc_albedo_ = GetShaderLocation(shader_, "albedo");
    loc_atmosphere_color_ = GetShaderLocation(shader_, "atmosphereColor");
    loc_ambient_ = GetShaderLocation(shader_, "ambient");
    loc_camera_position_ = GetShaderLocation(shader_, "cameraPosition");
    loc_rim_strength_ = GetShaderLocation(shader_, "rimStrength");

    if (ring_inner_radius_ > 0.0f && ring_outer_radius_ > ring_inner_radius_) {
        ring_mesh_ = make_ring_mesh(radius_ * ring_inner_radius_,
                                    radius_ * ring_outer_radius_);
        ring_mesh_ready_ = true;

        auto ring_result = shader_manager::instance().load(
            "planet.vs", "planet_ring.fs");
        ring_shader_ = ring_result.shader;
        ring_loaded_ = ring_result.success;
        if (ring_loaded_) {
            ring_material_ = {};
            ring_material_.shader = ring_shader_;
            ring_material_.maps = ring_maps_;

            loc_ring_center_ = GetShaderLocation(ring_shader_, "planetCenter");
            loc_ring_radius_ = GetShaderLocation(ring_shader_, "planetRadius");
            loc_ring_inner_ = GetShaderLocation(ring_shader_, "ringInner");
            loc_ring_outer_ = GetShaderLocation(ring_shader_, "ringOuter");
            loc_ring_color_ = GetShaderLocation(ring_shader_, "ringColor");
            loc_ring_sun_direction_ =
                GetShaderLocation(ring_shader_, "sunDirection");
            loc_ring_sun_color_ = GetShaderLocation(ring_shader_, "sunColor");
        }
    }
}

planet::~planet() {
    if (atmo_mesh_ready_) {
        UnloadMesh(atmo_mesh_);
    }
    if (ring_mesh_ready_) {
        UnloadMesh(ring_mesh_);
    }
    if (loaded_) {
        UnloadMesh(mesh_);
    }
    if (texture_.id != 0) {
        UnloadTexture(texture_);
    }
}

void planet::update(float dt) {
    spin_time_ += dt;
}

void planet::translate(const Vector3& delta) {
    position_ = Vector3Add(position_, delta);
}

void planet::on_warp_start() {
    preview_scale_ = 1.0f;

    if (warp_retreat_started_) {
        position_ = Vector3Subtract(position_, warp_retreat_offset_);
        draw_scale_ = 1.0f;
        warp_retreat_started_ = false;
        warp_retreat_offset_ = {};
    }

    set_visible(true);
}

void planet::set_preview_scale(float scale) {
    preview_scale_ = Clamp(scale, 0.0f, 1.0f);
    set_visible(preview_scale_ > 0.001f);
}

void planet::on_warp_progress(float progress, const Vector3& player_position,
                              const Vector3& forward) {
    if (!warp_retreat_started_) {
        warp_retreat_origin_ = position_;
        warp_retreat_direction_ = Vector3Negate(forward);
        warp_retreat_distance_ = Vector3Distance(position_, player_position)
            * kWarpRetreatDistanceFactor;
        warp_retreat_started_ = true;
    }

    const float t = Clamp(progress, 0.0f, 1.0f);
    warp_retreat_offset_ = Vector3Scale(
        warp_retreat_direction_, warp_retreat_distance_ * t);
    position_ = Vector3Add(warp_retreat_origin_, warp_retreat_offset_);
    draw_scale_ = 1.0f - t;

    if (t >= kWarpRetreatHideThreshold) {
        set_visible(false);
    }
}

void planet::draw(const camera_3d& cam, int window_height) const {
    (void)window_height;

    if (!loaded_) {
        return;
    }

    const Vector3 camera_position = cam.position();

    SetShaderValue(shader_, loc_sun_direction_, &sun_direction_, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, loc_sun_color_, &sun_color_, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, loc_albedo_, &albedo_, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, loc_atmosphere_color_, &atmosphere_color_, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, loc_ambient_, &ambient_, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, loc_camera_position_, &camera_position, SHADER_UNIFORM_VEC3);
    SetShaderValue(shader_, loc_rim_strength_, &rim_strength_, SHADER_UNIFORM_FLOAT);

    float spin = 0.0f;
    if (day_seconds_ > 0.0f) {
        spin = 2.0f * PI * spin_time_ / day_seconds_;
    }

    const float scale = draw_scale_ * preview_scale_;
    Matrix transform = MatrixScale(scale, scale, scale);
    transform = MatrixMultiply(transform, MatrixRotateZ(spin));
    transform = MatrixMultiply(
        transform, MatrixRotateX((axial_tilt_degrees_ - 90.0f) * DEG2RAD));
    transform = MatrixMultiply(
        transform, MatrixTranslate(position_.x, position_.y, position_.z));

    DrawMesh(mesh_, material_, transform);

    if (atmo_loaded_ && atmo_mesh_ready_) {
        const float planet_radius = radius_ * scale;
        Vector3 view_dir = Vector3Subtract(position_, camera_position);
        const float view_length = Vector3Length(view_dir);
        if (view_length > 1e-3f) {
            view_dir = Vector3Scale(view_dir, 1.0f / view_length);
        } else {
            view_dir = Vector3 { 0.0f, 0.0f, -1.0f };
        }
        Vector3 right = Vector3CrossProduct(view_dir, Vector3 { 0.0f, 1.0f, 0.0f });
        if (Vector3Length(right) < 1e-4f) {
            right = Vector3CrossProduct(
                view_dir, Vector3 { 0.0f, 0.0f, 1.0f });
        }
        right = Vector3Normalize(right);
        const Vector3 up = Vector3Normalize(
            Vector3CrossProduct(right, view_dir));
        const Vector3 center = Vector3Subtract(
            position_, Vector3Scale(view_dir, planet_radius * 0.22f));

        Matrix atmo_transform {};
        atmo_transform.m0 = right.x * planet_radius;
        atmo_transform.m1 = right.y * planet_radius;
        atmo_transform.m2 = right.z * planet_radius;
        atmo_transform.m3 = 0.0f;
        atmo_transform.m4 = up.x * planet_radius;
        atmo_transform.m5 = up.y * planet_radius;
        atmo_transform.m6 = up.z * planet_radius;
        atmo_transform.m7 = 0.0f;
        atmo_transform.m8 = view_dir.x * planet_radius;
        atmo_transform.m9 = view_dir.y * planet_radius;
        atmo_transform.m10 = view_dir.z * planet_radius;
        atmo_transform.m11 = 0.0f;
        atmo_transform.m12 = center.x;
        atmo_transform.m13 = center.y;
        atmo_transform.m14 = center.z;
        atmo_transform.m15 = 1.0f;

        Vector3 true_center = position_;
        float intensity = rim_strength_ * atmosphere_glow_;
        SetShaderValue(atmo_shader_, loc_atmo_atmosphere_color_,
                       &atmosphere_color_, SHADER_UNIFORM_VEC3);
        SetShaderValue(atmo_shader_, loc_atmo_sun_direction_, &sun_direction_,
                       SHADER_UNIFORM_VEC3);
        SetShaderValue(atmo_shader_, loc_atmo_camera_position_,
                       &camera_position, SHADER_UNIFORM_VEC3);
        SetShaderValue(atmo_shader_, loc_atmo_planet_center_, &true_center,
                       SHADER_UNIFORM_VEC3);
        SetShaderValue(atmo_shader_, loc_atmo_planet_radius_, &planet_radius,
                       SHADER_UNIFORM_FLOAT);
        SetShaderValue(atmo_shader_, loc_atmo_scale_height_,
                       &atmosphere_scale_height_, SHADER_UNIFORM_FLOAT);
        SetShaderValue(atmo_shader_, loc_atmo_intensity_, &intensity,
                       SHADER_UNIFORM_FLOAT);

        BeginBlendMode(BLEND_ADDITIVE);
        rlDisableDepthMask();
        DrawMesh(atmo_mesh_, atmo_material_, atmo_transform);
        rlEnableDepthMask();
        EndBlendMode();
    }

    if (ring_loaded_ && ring_mesh_ready_) {
        Vector3 center = position_;
        float planet_radius = radius_ * scale;
        SetShaderValue(ring_shader_, loc_ring_center_, &center,
                       SHADER_UNIFORM_VEC3);
        SetShaderValue(ring_shader_, loc_ring_radius_, &planet_radius,
                       SHADER_UNIFORM_FLOAT);
        SetShaderValue(ring_shader_, loc_ring_inner_, &ring_inner_radius_,
                       SHADER_UNIFORM_FLOAT);
        SetShaderValue(ring_shader_, loc_ring_outer_, &ring_outer_radius_,
                       SHADER_UNIFORM_FLOAT);
        SetShaderValue(ring_shader_, loc_ring_color_, &ring_color_,
                       SHADER_UNIFORM_VEC3);
        SetShaderValue(ring_shader_, loc_ring_sun_direction_, &sun_direction_,
                       SHADER_UNIFORM_VEC3);
        SetShaderValue(ring_shader_, loc_ring_sun_color_, &sun_color_,
                       SHADER_UNIFORM_VEC3);

        BeginBlendMode(BLEND_ALPHA);
        rlDisableDepthMask();
        rlDisableBackfaceCulling();
        DrawMesh(ring_mesh_, ring_material_, transform);
        rlEnableBackfaceCulling();
        rlEnableDepthMask();
        EndBlendMode();
    }
}
