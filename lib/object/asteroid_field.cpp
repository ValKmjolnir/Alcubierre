#include "object/asteroid_field.hpp"

#include <cmath>

#include <algorithm>
#include <utility>

#include "rendering/mesh_renderer.hpp"

namespace {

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

Mesh build_rock_mesh() {
    // One icosahedron subdivision (80 tris), pushed in and out per vertex and
    // emitted with flat face normals so the silhouette reads as faceted rock
    // instead of a smooth ball.
    const float t = (1.0f + sqrtf(5.0f)) * 0.5f;
    const Vector3 base[12] = {
        { -1.0f, t, 0.0f }, { 1.0f, t, 0.0f },
        { -1.0f, -t, 0.0f }, { 1.0f, -t, 0.0f },
        { 0.0f, -1.0f, t }, { 0.0f, 1.0f, t },
        { 0.0f, -1.0f, -t }, { 0.0f, 1.0f, -t },
        { t, 0.0f, -1.0f }, { t, 0.0f, 1.0f },
        { -t, 0.0f, -1.0f }, { -t, 0.0f, 1.0f },
    };
    const int base_faces[20][3] = {
        { 0, 11, 5 }, { 0, 5, 1 }, { 0, 1, 7 }, { 0, 7, 10 }, { 0, 10, 11 },
        { 1, 5, 9 }, { 5, 11, 4 }, { 11, 10, 2 }, { 10, 7, 6 }, { 7, 1, 8 },
        { 3, 9, 4 }, { 3, 4, 2 }, { 3, 2, 6 }, { 3, 6, 8 }, { 3, 8, 9 },
        { 4, 9, 5 }, { 2, 4, 11 }, { 6, 2, 10 }, { 8, 6, 7 }, { 9, 8, 1 },
    };

    std::vector<Vector3> dirs;
    dirs.reserve(42);
    for (int i = 0; i < 12; i++) {
        dirs.push_back(Vector3Normalize(base[i]));
    }

    auto midpoint = [&](int a, int b) {
        const Vector3 m = Vector3Normalize(Vector3Add(dirs[a], dirs[b]));
        for (size_t i = 0; i < dirs.size(); i++) {
            if (Vector3Distance(dirs[i], m) < 1e-4f) {
                return static_cast<int>(i);
            }
        }
        dirs.push_back(m);
        return static_cast<int>(dirs.size()) - 1;
    };

    struct rock_tri {
        int a;
        int b;
        int c;
    };
    std::vector<rock_tri> tris;
    tris.reserve(80);
    for (const auto& f : base_faces) {
        const int ab = midpoint(f[0], f[1]);
        const int bc = midpoint(f[1], f[2]);
        const int ca = midpoint(f[2], f[0]);
        tris.push_back({ f[0], ab, ca });
        tris.push_back({ f[1], bc, ab });
        tris.push_back({ f[2], ca, bc });
        tris.push_back({ ab, bc, ca });
    }

    std::vector<Vector3> pos(dirs.size());
    for (size_t i = 0; i < dirs.size(); i++) {
        const unsigned int h = mix_hash(static_cast<unsigned int>(i * 2654435761u));
        const float u = float(h & 0xffffu) / 65535.0f;
        pos[i] = Vector3Scale(dirs[i], 0.72f + 0.48f * u);
    }

    Mesh mesh {};
    mesh.vertexCount = static_cast<int>(tris.size()) * 3;
    mesh.triangleCount = static_cast<int>(tris.size());
    mesh.vertices = static_cast<float*>(
        MemAlloc(sizeof(float) * 3 * mesh.vertexCount));
    mesh.normals = static_cast<float*>(
        MemAlloc(sizeof(float) * 3 * mesh.vertexCount));
    mesh.texcoords = static_cast<float*>(
        MemAlloc(sizeof(float) * 2 * mesh.vertexCount));
    mesh.indices = static_cast<unsigned short*>(
        MemAlloc(sizeof(unsigned short) * 3 * mesh.triangleCount));

    int v = 0;
    int idx = 0;
    for (const rock_tri& tri : tris) {
        Vector3 p0 = pos[tri.a];
        Vector3 p1 = pos[tri.b];
        Vector3 p2 = pos[tri.c];
        Vector3 normal = Vector3Normalize(Vector3CrossProduct(
            Vector3Subtract(p1, p0), Vector3Subtract(p2, p0)));
        const Vector3 centroid = Vector3Scale(
            Vector3Add(Vector3Add(p0, p1), p2), 1.0f / 3.0f);
        if (Vector3DotProduct(normal, centroid) < 0.0f) {
            std::swap(p1, p2);
            normal = Vector3Negate(normal);
        }
        const Vector3 pts[3] = { p0, p1, p2 };
        for (int k = 0; k < 3; k++) {
            mesh.vertices[v * 3 + 0] = pts[k].x;
            mesh.vertices[v * 3 + 1] = pts[k].y;
            mesh.vertices[v * 3 + 2] = pts[k].z;
            mesh.normals[v * 3 + 0] = normal.x;
            mesh.normals[v * 3 + 1] = normal.y;
            mesh.normals[v * 3 + 2] = normal.z;
            mesh.texcoords[v * 2 + 0] = 0.5f;
            mesh.texcoords[v * 2 + 1] = 0.5f;
            mesh.indices[idx++] = static_cast<unsigned short>(v);
            v++;
        }
    }

    UploadMesh(&mesh, false);
    return mesh;
}

const Mesh& cached_rock_mesh() {
    static const Mesh mesh = build_rock_mesh();
    return mesh;
}

struct frustum_culler {
    bool valid = false;
    Vector3 origin {};
    Vector3 forward {};
    Vector3 right_plane {};
    Vector3 left_plane {};
    Vector3 top_plane {};
    Vector3 bottom_plane {};

    explicit frustum_culler(const camera_3d& camera) {
        const int width = GetScreenWidth();
        const int height = GetScreenHeight();
        if (width <= 0 || height <= 0 || camera.fovy() <= 0.0f) {
            return;
        }

        const Vector3 f = camera.forward();
        const Vector3 r = Vector3CrossProduct(f, camera.up());
        if (Vector3Length(f) < 1e-4f || Vector3Length(r) < 1e-4f) {
            return;
        }

        forward = Vector3Normalize(f);
        const Vector3 right = Vector3Normalize(r);
        const Vector3 up = Vector3Normalize(Vector3CrossProduct(right, forward));

        const float aspect = static_cast<float>(width) / static_cast<float>(height);
        const float tan_y = tanf(camera.fovy() * 0.5f * DEG2RAD);
        const float tan_x = tan_y * aspect;
        const float inv_y = 1.0f / sqrtf(1.0f + tan_y * tan_y);
        const float inv_x = 1.0f / sqrtf(1.0f + tan_x * tan_x);
        const float sin_x = tan_x * inv_x;
        const float cos_x = inv_x;
        const float sin_y = tan_y * inv_y;
        const float cos_y = inv_y;

        right_plane = Vector3Subtract(Vector3Scale(right, cos_x),
                                      Vector3Scale(forward, sin_x));
        left_plane = Vector3Subtract(Vector3Scale(forward, -sin_x),
                                     Vector3Scale(right, cos_x));
        top_plane = Vector3Subtract(Vector3Scale(up, cos_y),
                                    Vector3Scale(forward, sin_y));
        bottom_plane = Vector3Subtract(Vector3Scale(forward, -sin_y),
                                       Vector3Scale(up, cos_y));
        origin = camera.position();
        valid = true;
    }

    bool sees_sphere(const Vector3& center, float radius) const {
        if (!valid) {
            return true;
        }
        const Vector3 d = Vector3Subtract(center, origin);
        if (Vector3DotProduct(d, forward) < -radius) return false;
        if (Vector3DotProduct(d, right_plane) > radius) return false;
        if (Vector3DotProduct(d, left_plane) > radius) return false;
        if (Vector3DotProduct(d, top_plane) > radius) return false;
        if (Vector3DotProduct(d, bottom_plane) > radius) return false;
        return true;
    }
};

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
    if (reserve <= 0) {
        reserve = 0;
        respawn_remaining = kAsteroidRespawnSeconds;
    }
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
    // Render vertices can reach 1.2x the rock scale, so the pick sphere has
    // to cover the visible silhouette.
    const float hit_radius = radius() * 1.2f;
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
    : asteroid_field(renderer, seed, asteroid_field_config {}) {}

asteroid_field::asteroid_field(mesh_renderer& renderer, unsigned int seed,
                               const asteroid_field_config& config)
    : renderer_(&renderer)
    , rock_(&cached_rock_mesh()) {
    unsigned int state = seed;

    rocks_.reserve(config.rock_count + config.large_rock_count);
    for (int i = 0; i < config.rock_count; i++) {
        const float angle = next_random(state) * 2.0f * PI;
        const float radius = config.inner_radius
            + next_random(state) * (config.outer_radius - config.inner_radius);
        const float height = (next_random(state) - 0.5f) * config.height_range;

        asteroid_rock r;
        r.position = {
            cosf(angle) * radius,
            height,
            sinf(angle) * radius
        };

        const bool fragment = float(i % 100) < config.fragment_fraction * 100.0f;
        const float base = fragment
            ? config.fragment_size_min
                + next_random(state)
                    * (config.fragment_size_max - config.fragment_size_min)
            : config.rock_size_min
                + next_random(state)
                    * (config.rock_size_max - config.rock_size_min);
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

    for (int i = 0; i < config.large_rock_count; i++) {
        const float angle = next_random(state) * 2.0f * PI;
        const float radius = config.large_radius_min
            + next_random(state)
                * (config.large_radius_max - config.large_radius_min);

        asteroid_rock r;
        r.position = {
            cosf(angle) * radius,
            (next_random(state) - 0.5f) * config.large_height_range,
            sinf(angle) * radius
        };
        const float base = config.large_size_min
            + next_random(state)
                * (config.large_size_max - config.large_size_min);
        r.scale = { base, base * 0.8f, base * 0.9f };
        r.yaw_deg = next_random(state) * 360.0f;
        r.pitch_deg = next_random(state) * 360.0f;
        r.albedo = kAlbedos[(i + 1) % (sizeof(kAlbedos) / sizeof(kAlbedos[0]))];
        assign_ore(r, seed, config.rock_count + i, base, true);
        rocks_.push_back(r);
    }

    for (asteroid_rock& r : rocks_) {
        if (r.listed) {
            targets_.push_back(&r);
        }
    }

    base_transforms_.reserve(rocks_.size());
    for (const asteroid_rock& r : rocks_) {
        Matrix base = MatrixScale(r.scale.x, r.scale.y, r.scale.z);
        base = MatrixMultiply(base, MatrixRotateY(r.yaw_deg * DEG2RAD));
        base = MatrixMultiply(base, MatrixRotateX(r.pitch_deg * DEG2RAD));
        base_transforms_.push_back(base);
    }
}

asteroid_field_state asteroid_field::export_state() const {
    asteroid_field_state state;
    export_state(state);
    return state;
}

void asteroid_field::export_state(asteroid_field_state& state) const {
    state.changes.clear();
    for (size_t i = 0; i < rocks_.size(); i++) {
        if (rocks_[i].reserve == rocks_[i].max_reserve) {
            continue;
        }
        asteroid_rock_state change;
        change.index = static_cast<int>(i);
        change.reserve = std::clamp(
            rocks_[i].reserve, 0, rocks_[i].max_reserve);
        change.respawn_remaining = rocks_[i].respawn_remaining;
        state.changes.push_back(change);
    }
}

void asteroid_field::restore_state(const asteroid_field_state& state) {
    for (asteroid_rock& rock : rocks_) {
        rock.reserve = rock.max_reserve;
        rock.respawn_remaining = 0.0f;
    }
    for (const asteroid_rock_state& change : state.changes) {
        if (change.index < 0 || change.index >= int(rocks_.size())) {
            continue;
        }
        asteroid_rock& rock = rocks_[static_cast<size_t>(change.index)];
        rock.reserve = std::clamp(change.reserve, 0, rock.max_reserve);
        if (rock.reserve <= 0) {
            if (change.respawn_remaining < 0.0f) {
                rock.respawn_remaining = kAsteroidRespawnSeconds;
            } else if (change.respawn_remaining == 0.0f) {
                rock.reserve = rock.max_reserve;
            } else {
                rock.respawn_remaining = change.respawn_remaining;
            }
        }
    }
}

void advance_asteroid_field_state(asteroid_field_state& state, float seconds) {
    if (seconds <= 0.0f) {
        return;
    }
    for (asteroid_rock_state& change : state.changes) {
        if (change.reserve > 0) {
            continue;
        }
        float remaining = change.respawn_remaining < 0.0f
            ? kAsteroidRespawnSeconds
            : change.respawn_remaining;
        remaining -= seconds;
        change.respawn_remaining = remaining > 0.0f ? remaining : 0.0f;
    }
}

void asteroid_field::update(float dt) {
    if (dt <= 0.0f) {
        return;
    }
    for (asteroid_rock& rock : rocks_) {
        if (rock.reserve > 0 || rock.respawn_remaining <= 0.0f) {
            continue;
        }
        rock.respawn_remaining -= dt;
        if (rock.respawn_remaining <= 0.0f) {
            rock.respawn_remaining = 0.0f;
            rock.reserve = rock.max_reserve;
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
    (void)window_height;

    if (preview_scale_ <= 0.001f) {
        return;
    }

    const bool preview_scaled = preview_scale_ < 1.0f;
    const frustum_culler culler(camera);
    for (size_t i = 0; i < rocks_.size(); i++) {
        const asteroid_rock& r = rocks_[i];
        if (r.destroyed()) {
            continue;
        }
        if (!culler.sees_sphere(r.position, r.radius() * 1.25f)) {
            continue;
        }
        Matrix transform;
        if (preview_scaled) {
            transform = MatrixScale(
                r.scale.x * preview_scale_,
                r.scale.y * preview_scale_,
                r.scale.z * preview_scale_);
            transform = MatrixMultiply(transform, MatrixRotateY(r.yaw_deg * DEG2RAD));
            transform = MatrixMultiply(transform, MatrixRotateX(r.pitch_deg * DEG2RAD));
        } else {
            transform = base_transforms_[i];
        }
        transform = MatrixMultiply(
            transform, MatrixTranslate(r.position.x, r.position.y, r.position.z));

        const lit_surface surface { r.albedo, 0.06f, 8.0f, {} };
        renderer_->draw_lit_mesh(*rock_, transform, surface);
    }
}
