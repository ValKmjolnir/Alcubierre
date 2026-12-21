#include "object/asteroid_field.hpp"

#include <cmath>

#include <algorithm>

#include "rendering/mesh_renderer.hpp"

namespace {

constexpr int kRockCount = 96;
constexpr int kLargeRockCount = 4;
constexpr float kInnerRadius = 700.0f;
constexpr float kOuterRadius = 4200.0f;

const Color kAlbedos[] = {
    { 118, 116, 112, 255 },
    { 96, 94, 92, 255 },
    { 132, 126, 116, 255 },
    { 84, 86, 90, 255 },
};

float next_random(unsigned int& state) {
    state = state * 1664525u + 1013904223u;
    return float(state >> 8) / float(1 << 24);
}

unsigned int mix_hash(unsigned int x) {
    x ^= x >> 16;
    x *= 0x7feb352dU;
    x ^= x >> 15;
    x *= 0x846ca68bU;
    x ^= x >> 16;
    return x;
}

void assign_ore(asteroid_rock& r, unsigned int seed, int index, float base,
                bool listed) {
    const unsigned int h = mix_hash(
        seed ^ (static_cast<unsigned int>(index + 1) * 0x9e3779b1u));
    r.ore = (h % 100u) < 70u ? ore_kind::iron : ore_kind::titanium;
    r.listed = listed;
    const int amount = static_cast<int>(
        lroundf(base * (listed ? 2.0f : 0.35f)));
    r.max_reserve = std::max(amount, 1);
    r.reserve = r.max_reserve;
}

const Mesh& cached_rock_mesh() {
    static const Mesh mesh = GenMeshSphere(1.0f, 7, 5);
    return mesh;
}

}

float asteroid_rock::radius() const {
    return fmaxf(scale.x, fmaxf(scale.y, scale.z));
}

int asteroid_rock::extract_ore(int amount) {
    if (amount <= 0 || reserve <= 0) {
        return 0;
    }
    const int taken = std::min(amount, reserve);
    reserve -= taken;
    return taken;
}

float asteroid_rock::reserve_fraction() const {
    if (max_reserve <= 0) {
        return 0.0f;
    }
    return Clamp(static_cast<float>(reserve)
                     / static_cast<float>(max_reserve),
                 0.0f, 1.0f);
}

bool asteroid_rock::blocks_line(const Vector3& from, const Vector3& to) const {
    if (destroyed()) {
        return false;
    }
    const Vector3 delta = Vector3Subtract(to, from);
    const float length = Vector3Length(delta);
    if (length < 1e-5f) {
        return false;
    }

    const Vector3 direction = Vector3Scale(delta, 1.0f / length);
    const float hit_radius = radius();
    const Vector3 offset = Vector3Subtract(from, position);
    const float b = Vector3DotProduct(offset, direction);
    const float c = Vector3DotProduct(offset, offset) - hit_radius * hit_radius;
    const float discriminant = b * b - c;
    if (discriminant < 0.0f) {
        return false;
    }

    const float root = sqrtf(discriminant);
    const float t0 = -b - root;
    const float t1 = -b + root;
    return (t0 >= 0.0f && t0 <= length) || (t1 >= 0.0f && t1 <= length);
}

const char* asteroid_rock::target_name() const {
    return ore == ore_kind::iron ? "Iron Asteroid" : "Titanium Asteroid";
}

asteroid_field::asteroid_field(mesh_renderer& renderer, unsigned int seed)
    : renderer_(&renderer)
    , rock_(&cached_rock_mesh()) {
    unsigned int state = seed;

    rocks_.reserve(kRockCount + kLargeRockCount);
    for (int i = 0; i < kRockCount; i++) {
        const float angle = next_random(state) * 2.0f * PI;
        const float radius = kInnerRadius
            + next_random(state) * (kOuterRadius - kInnerRadius);
        const float height = (next_random(state) - 0.5f) * 520.0f;

        asteroid_rock r;
        r.position = {
            cosf(angle) * radius,
            height,
            sinf(angle) * radius
        };

        const float base = 12.0f + next_random(state) * 46.0f;
        r.scale = {
            base * (0.8f + next_random(state) * 0.7f),
            base * (0.7f + next_random(state) * 0.6f),
            base * (0.8f + next_random(state) * 0.7f)
        };
        r.yaw_deg = next_random(state) * 360.0f;
        r.pitch_deg = next_random(state) * 360.0f;
        r.albedo = kAlbedos[i % (sizeof(kAlbedos) / sizeof(kAlbedos[0]))];
        assign_ore(r, seed, i, base, false);
        rocks_.push_back(r);
    }

    for (int i = 0; i < kLargeRockCount; i++) {
        const float angle = next_random(state) * 2.0f * PI;
        const float radius = 1200.0f + next_random(state) * 2200.0f;

        asteroid_rock r;
        r.position = {
            cosf(angle) * radius,
            (next_random(state) - 0.5f) * 240.0f,
            sinf(angle) * radius
        };
        const float base = 180.0f + next_random(state) * 160.0f;
        r.scale = { base, base * 0.8f, base * 0.9f };
        r.yaw_deg = next_random(state) * 360.0f;
        r.pitch_deg = next_random(state) * 360.0f;
        r.albedo = kAlbedos[(i + 1) % (sizeof(kAlbedos) / sizeof(kAlbedos[0]))];
        assign_ore(r, seed, kRockCount + i, base, true);
        rocks_.push_back(r);
    }

    for (asteroid_rock& r : rocks_) {
        if (r.listed) {
            targets_.push_back(&r);
        }
    }
}

void asteroid_field::translate(const Vector3& delta) {
    for (asteroid_rock& r : rocks_) {
        r.position = Vector3Add(r.position, delta);
    }
}

void asteroid_field::set_preview_scale(float scale) {
    preview_scale_ = Clamp(scale, 0.0f, 1.0f);
}

bool asteroid_field::blocks_line(const Vector3& from, const Vector3& to) const {
    for (const asteroid_rock& r : rocks_) {
        if (r.blocks_line(from, to)) {
            return true;
        }
    }
    return false;
}

void asteroid_field::draw(const camera_3d& camera, int window_height) const {
    (void)camera;
    (void)window_height;

    if (preview_scale_ <= 0.001f) {
        return;
    }

    for (const asteroid_rock& r : rocks_) {
        if (r.destroyed()) {
            continue;
        }
        Matrix transform = MatrixScale(
            r.scale.x * preview_scale_,
            r.scale.y * preview_scale_,
            r.scale.z * preview_scale_);
        transform = MatrixMultiply(transform, MatrixRotateY(r.yaw_deg * DEG2RAD));
        transform = MatrixMultiply(transform, MatrixRotateX(r.pitch_deg * DEG2RAD));
        transform = MatrixMultiply(
            transform, MatrixTranslate(r.position.x, r.position.y, r.position.z));

        const lit_surface surface { r.albedo, 0.06f, 8.0f, {} };
        renderer_->draw_lit_mesh(*rock_, transform, surface);
    }
}
