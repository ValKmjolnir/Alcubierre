#include "object/gate_object.hpp"

#include <cmath>

#include "object/model_object.hpp"
#include "rendering/mesh_renderer.hpp"

namespace {

constexpr float kRingRadius = 170.0f;
constexpr float kRingThickness = 16.0f;
constexpr float kInnerRingRadius = 120.0f;
constexpr float kInnerRingThickness = 7.0f;
constexpr float kPortalRadius = 130.0f;
constexpr float kPylonWidth = 30.0f;
constexpr float kPylonLength = 74.0f;
constexpr int kPylonCount = 4;
constexpr float kBoundingRadius = 228.0f;
constexpr float kTiltDegrees = 0.0f;

const Color kRingColor { 150, 162, 180, 255 };
const Color kInnerRingColor { 60, 170, 205, 255 };
const Color kPylonColor { 104, 114, 132, 255 };
const Color kPortalColor { 30, 150, 215, 24 };

struct gate_meshes {
    Mesh ring;
    Mesh inner_ring;
    Mesh pylon;
};

// GenMeshTorus in this raylib build ignores its first argument and always
// makes the tube half the ring radius, so build the ring with real control.
Mesh gen_ring_mesh(float ring_radius, float tube_radius, int ring_segments,
                   int tube_segments) {
    Mesh mesh = { 0 };
    const int tube_verts = tube_segments + 1;

    mesh.vertexCount = (ring_segments + 1) * tube_verts;
    mesh.triangleCount = ring_segments * tube_segments * 2;
    mesh.vertices = static_cast<float*>(
        MemAlloc(sizeof(float) * 3 * mesh.vertexCount));
    mesh.normals = static_cast<float*>(
        MemAlloc(sizeof(float) * 3 * mesh.vertexCount));
    mesh.texcoords = static_cast<float*>(
        MemAlloc(sizeof(float) * 2 * mesh.vertexCount));
    mesh.indices = static_cast<unsigned short*>(
        MemAlloc(sizeof(unsigned short) * 3 * mesh.triangleCount));

    int vertex = 0;
    for (int i = 0; i <= ring_segments; i++) {
        const float u = static_cast<float>(i) / ring_segments;
        const float theta = u * 2.0f * PI;
        const float cos_t = cosf(theta);
        const float sin_t = sinf(theta);

        for (int j = 0; j <= tube_segments; j++) {
            const float w = static_cast<float>(j) / tube_segments;
            const float phi = w * 2.0f * PI;
            const float cos_p = cosf(phi);
            const float sin_p = sinf(phi);
            const float radius = ring_radius + tube_radius * cos_p;

            mesh.vertices[vertex * 3 + 0] = radius * cos_t;
            mesh.vertices[vertex * 3 + 1] = radius * sin_t;
            mesh.vertices[vertex * 3 + 2] = tube_radius * sin_p;

            mesh.normals[vertex * 3 + 0] = cos_p * cos_t;
            mesh.normals[vertex * 3 + 1] = cos_p * sin_t;
            mesh.normals[vertex * 3 + 2] = sin_p;

            mesh.texcoords[vertex * 2 + 0] = u;
            mesh.texcoords[vertex * 2 + 1] = w;
            vertex++;
        }
    }

    int index = 0;
    for (int i = 0; i < ring_segments; i++) {
        for (int j = 0; j < tube_segments; j++) {
            const unsigned short a = static_cast<unsigned short>(i * tube_verts + j);
            const unsigned short b = static_cast<unsigned short>((i + 1) * tube_verts + j);
            const unsigned short c = static_cast<unsigned short>((i + 1) * tube_verts + j + 1);
            const unsigned short d = static_cast<unsigned short>(i * tube_verts + j + 1);
            mesh.indices[index++] = a;
            mesh.indices[index++] = b;
            mesh.indices[index++] = c;
            mesh.indices[index++] = a;
            mesh.indices[index++] = c;
            mesh.indices[index++] = d;
        }
    }

    UploadMesh(&mesh, false);
    return mesh;
}

const gate_meshes& cached_gate_meshes() {
    static const gate_meshes meshes {
        gen_ring_mesh(kRingRadius, kRingThickness, 64, 12),
        gen_ring_mesh(kInnerRingRadius, kInnerRingThickness, 48, 8),
        GenMeshCube(kPylonWidth, kPylonLength, kPylonWidth)
    };
    return meshes;
}

}

gate_object::gate_object(mesh_renderer& renderer, const Vector3& position,
                         float yaw_deg, const char* model_path,
                         float model_length)
    : renderer_(&renderer)
    , position_(position)
    , yaw_deg_(yaw_deg)
    , ring_(&cached_gate_meshes().ring)
    , inner_ring_(&cached_gate_meshes().inner_ring)
    , pylon_(&cached_gate_meshes().pylon) {
    if (model_path && model_length > 0.0f) {
        model_ = std::make_unique<model_object>(
            renderer, model_path, model_length, position, yaw_deg);
    }
}

gate_object::~gate_object() = default;

void gate_object::translate(const Vector3& delta) {
    position_ = Vector3Add(position_, delta);
    if (model_ && model_->loaded()) {
        model_->translate(delta);
    }
}

void gate_object::set_preview_scale(float scale) {
    preview_scale_ = Clamp(scale, 0.0f, 1.0f);
    if (model_) {
        model_->set_preview_scale(scale);
    }
}

void gate_object::draw(const camera_3d& camera, int window_height) const {
    if (preview_scale_ <= 0.001f) {
        return;
    }

    if (model_ && model_->loaded()) {
        model_->draw(camera, window_height);
    } else {
        (void)camera;
        (void)window_height;

        Matrix base = MatrixScale(preview_scale_, preview_scale_, preview_scale_);
        base = MatrixMultiply(base, MatrixRotateY(yaw_deg_ * DEG2RAD));
        base = MatrixMultiply(base, MatrixRotateX(kTiltDegrees * DEG2RAD));
        base = MatrixMultiply(
            base, MatrixTranslate(position_.x, position_.y, position_.z));

        const lit_surface ring_surface { kRingColor, 0.30f, 14.0f, {} };
        const lit_surface inner_surface { kInnerRingColor, 0.20f, 10.0f, {} };
        const lit_surface pylon_surface { kPylonColor, 0.22f, 10.0f, {} };

        renderer_->draw_lit_mesh(*ring_, base, ring_surface);
        renderer_->draw_lit_mesh(*inner_ring_, base, inner_surface);

        const Matrix radial_roll = MatrixRotateZ(90.0f * DEG2RAD);
        for (int i = 0; i < kPylonCount; i++) {
            const float angle = i * 2.0f * PI / kPylonCount;
            Matrix local = MatrixMultiply(
                radial_roll,
                MatrixTranslate(
                    kRingRadius + kPylonLength * 0.35f, 0.0f, 0.0f));
            local = MatrixMultiply(local, MatrixRotateZ(angle));
            renderer_->draw_lit_mesh(
                *pylon_, MatrixMultiply(local, base), pylon_surface);
        }
    }

    const Vector3 normal {
        sinf(yaw_deg_ * DEG2RAD), 0.0f, cosf(yaw_deg_ * DEG2RAD)
    };
    const float radius = kPortalRadius * preview_scale_;
    const Vector3 a = Vector3Subtract(position_, Vector3Scale(normal, 1.0f));
    const Vector3 b = Vector3Add(position_, Vector3Scale(normal, 1.0f));

    BeginBlendMode(BLEND_ADDITIVE);
    DrawCylinderEx(a, b, radius, radius, 48, kPortalColor);
    EndBlendMode();
}

bool gate_object::blocks_line(const Vector3& from, const Vector3& to) const {
    if (model_ && model_->loaded()) {
        return model_->blocks_line(from, to);
    }

    const Vector3 delta = Vector3Subtract(to, from);
    const float length = Vector3Length(delta);
    if (length < 1e-5f) {
        return false;
    }

    const Vector3 direction = Vector3Scale(delta, 1.0f / length);
    const Vector3 offset = Vector3Subtract(from, position_);
    const float b = Vector3DotProduct(offset, direction);
    const float c = Vector3DotProduct(offset, offset)
        - kBoundingRadius * kBoundingRadius;
    const float discriminant = b * b - c;
    if (discriminant < 0.0f) {
        return false;
    }

    const float root = sqrtf(discriminant);
    const float t0 = -b - root;
    const float t1 = -b + root;
    return (t0 >= 0.0f && t0 <= length) || (t1 >= 0.0f && t1 <= length);
}
