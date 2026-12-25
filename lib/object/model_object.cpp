#include "object/model_object.hpp"

#include <raymath.h>

#include <cmath>
#include <string>
#include <unordered_map>

#include "rendering/mesh_renderer.hpp"

namespace {

constexpr float kSpecStrength = 0.4f;
constexpr float kShininess = 14.0f;

std::unordered_map<std::string, Model> model_cache;

Model* load_cached_model(const char* path) {
    auto found = model_cache.find(path);
    if (found != model_cache.end()) {
        return &found->second;
    }

    Model model = LoadModel(path);
    if (model.meshCount == 0) {
        return nullptr;
    }

    auto inserted = model_cache.emplace(path, model);
    return &inserted.first->second;
}

// lit_object.fs pushes anything above ~0.5 albedo straight to white at this
// scene's star intensity; kit assets ship much brighter base colours, so bring
// them into the range the hand-authored hulls sit in.
constexpr float kAlbedoScale = 0.6f;

bool ray_hits_triangle(const Vector3& a, const Vector3& b, const Vector3& v0,
                       const Vector3& v1, const Vector3& v2) {
    constexpr float kEpsilon = 1e-6f;
    const Vector3 dir = Vector3Subtract(b, a);
    const Vector3 edge1 = Vector3Subtract(v1, v0);
    const Vector3 edge2 = Vector3Subtract(v2, v0);
    const Vector3 p = Vector3CrossProduct(dir, edge2);
    const float det = Vector3DotProduct(edge1, p);
    if (fabsf(det) < kEpsilon) {
        return false;
    }
    const float inv_det = 1.0f / det;
    const Vector3 tvec = Vector3Subtract(a, v0);
    const float u = Vector3DotProduct(tvec, p) * inv_det;
    if (u < 0.0f || u > 1.0f) {
        return false;
    }
    const Vector3 q = Vector3CrossProduct(tvec, edge1);
    const float v = Vector3DotProduct(dir, q) * inv_det;
    if (v < 0.0f || u + v > 1.0f) {
        return false;
    }
    const float t = Vector3DotProduct(edge2, q) * inv_det;
    return t >= 0.0f && t <= 1.0f;
}

bool ray_hits_bounds(const Vector3& a, const Vector3& b, const BoundingBox& box) {
    const float origin[3] = { a.x, a.y, a.z };
    const float dir[3] = { b.x - a.x, b.y - a.y, b.z - a.z };
    const float lo[3] = { box.min.x, box.min.y, box.min.z };
    const float hi[3] = { box.max.x, box.max.y, box.max.z };

    float tmin = 0.0f;
    float tmax = 1.0f;
    for (int i = 0; i < 3; i++) {
        if (fabsf(dir[i]) < 1e-6f) {
            if (origin[i] < lo[i] || origin[i] > hi[i]) return false;
            continue;
        }
        float t1 = (lo[i] - origin[i]) / dir[i];
        float t2 = (hi[i] - origin[i]) / dir[i];
        if (t1 > t2) { float tmp = t1; t1 = t2; t2 = tmp; }
        if (t1 > tmin) tmin = t1;
        if (t2 < tmax) tmax = t2;
        if (tmin > tmax) return false;
    }
    return tmax > 0.0f;
}

} // namespace

model_object::model_object(mesh_renderer& renderer, const char* path, float target_length,
                           const Vector3& position, float yaw_deg, Color tint)
    : renderer_(&renderer)
    , tint_(tint) {
    model_ = load_cached_model(path);
    if (!model_) {
        return;
    }

    loaded_ = true;
    bounds_ = GetModelBoundingBox(*model_);

    const Vector3 size = Vector3Subtract(bounds_.max, bounds_.min);
    const float longest = fmaxf(size.x, fmaxf(size.y, size.z));
    scale_ = (longest > 1e-6f) ? (target_length / longest) : 1.0f;

    // Kit assets are rarely centred on their origin, so recentre on the bounds
    // before placing: the position argument then means the hull centre.
    center_ = Vector3Scale(Vector3Add(bounds_.min, bounds_.max), 0.5f);
    position_ = position;
    yaw_deg_ = yaw_deg;
    update_world();
}

void model_object::update_world() {
    world_ = MatrixScale(scale_, scale_, scale_);
    world_ = MatrixMultiply(
        world_,
        MatrixTranslate(-center_.x * scale_, -center_.y * scale_, -center_.z * scale_));
    world_ = MatrixMultiply(world_, MatrixRotateY(yaw_deg_ * DEG2RAD));
    world_ = MatrixMultiply(
        world_, MatrixTranslate(position_.x, position_.y, position_.z));
    world_inv_ = MatrixInvert(world_);
}

void model_object::set_pose(const Vector3& position, float yaw_deg) {
    position_ = position;
    yaw_deg_ = yaw_deg;
    update_world();
}

Vector3 model_object::model_to_world(const Vector3& model_point) const {
    return Vector3Transform(model_point, world_);
}

Vector3 model_object::model_direction_to_world(
    const Vector3& model_direction) const {
    return Vector3Transform(
        model_direction, MatrixRotateY(yaw_deg_ * DEG2RAD));
}

void model_object::translate(const Vector3& delta) {
    set_pose(Vector3Add(position_, delta), yaw_deg_);
}

void model_object::set_preview_scale(float scale) {
    preview_scale_ = Clamp(scale, 0.0f, 1.0f);
}

model_object::~model_object() = default;

void model_object::draw(const camera_3d& cam, int window_height) const {
    (void)cam;
    (void)window_height;
    if (!loaded_ || !model_) {
        return;
    }

    if (preview_scale_ <= 0.001f) {
        return;
    }

    Matrix transform = MatrixMultiply(model_->transform, world_);
    if (preview_scale_ < 1.0f) {
        transform = MatrixMultiply(
            transform,
            MatrixTranslate(-position_.x, -position_.y, -position_.z));
        transform = MatrixMultiply(
            transform,
            MatrixScale(preview_scale_, preview_scale_, preview_scale_));
        transform = MatrixMultiply(
            transform,
            MatrixTranslate(position_.x, position_.y, position_.z));
    }

    for (int i = 0; i < model_->meshCount; i++) {
        const int index = model_->meshMaterial[i];

        lit_surface surface;
        surface.albedo = Color { 255, 255, 255, 255 };
        surface.spec_strength = kSpecStrength;
        surface.shininess = kShininess;

        if (index >= 0 && index < model_->materialCount) {
            const Material& material = model_->materials[index];
            const Color color = material.maps[MATERIAL_MAP_DIFFUSE].color;
            surface.albedo = Color {
                static_cast<unsigned char>(
                    color.r * kAlbedoScale * tint_.r / 255.0f),
                static_cast<unsigned char>(
                    color.g * kAlbedoScale * tint_.g / 255.0f),
                static_cast<unsigned char>(
                    color.b * kAlbedoScale * tint_.b / 255.0f),
                255
            };
            surface.texture = material.maps[MATERIAL_MAP_DIFFUSE].texture;
        }

        renderer_->draw_lit_mesh(model_->meshes[i], transform, surface);
    }
}

bool model_object::blocks_line(const Vector3& from, const Vector3& to) const {
    if (!loaded_) {
        return false;
    }

    return ray_hits_bounds(Vector3Transform(from, world_inv_),
                           Vector3Transform(to, world_inv_), bounds_);
}

bool model_object::hits_mesh(const Vector3& from, const Vector3& to) const {
    if (!loaded_ || !model_) {
        return false;
    }

    const Matrix inv = MatrixInvert(MatrixMultiply(model_->transform, world_));
    const Vector3 a = Vector3Transform(from, inv);
    const Vector3 b = Vector3Transform(to, inv);
    if (!ray_hits_bounds(a, b, bounds_)) {
        return false;
    }

    for (int m = 0; m < model_->meshCount; m++) {
        const Mesh& mesh = model_->meshes[m];
        if (!mesh.vertices || mesh.vertexCount < 3 || mesh.triangleCount <= 0) {
            continue;
        }
        for (int tri = 0; tri < mesh.triangleCount; tri++) {
            int i0 = tri * 3;
            int i1 = i0 + 1;
            int i2 = i0 + 2;
            if (mesh.indices) {
                i0 = mesh.indices[i0];
                i1 = mesh.indices[i1];
                i2 = mesh.indices[i2];
            }
            if (i0 >= mesh.vertexCount || i1 >= mesh.vertexCount
                || i2 >= mesh.vertexCount) {
                continue;
            }
            const Vector3 v0 {
                mesh.vertices[i0 * 3], mesh.vertices[i0 * 3 + 1],
                mesh.vertices[i0 * 3 + 2]
            };
            const Vector3 v1 {
                mesh.vertices[i1 * 3], mesh.vertices[i1 * 3 + 1],
                mesh.vertices[i1 * 3 + 2]
            };
            const Vector3 v2 {
                mesh.vertices[i2 * 3], mesh.vertices[i2 * 3 + 1],
                mesh.vertices[i2 * 3 + 2]
            };
            if (ray_hits_triangle(a, b, v0, v1, v2)) {
                return true;
            }
        }
    }
    return false;
}

bool model_object::hull_half_extents(Vector3& half_extents) const {
    if (!loaded_) {
        return false;
    }

    const Vector3 size = Vector3Subtract(bounds_.max, bounds_.min);
    half_extents = Vector3Scale(size, scale_ * 0.5f);
    return true;
}
