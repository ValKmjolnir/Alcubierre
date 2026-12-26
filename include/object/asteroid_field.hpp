#pragma once

#include <raylib.h>
#include <raymath.h>

#include <vector>

#include "combat/targetable.hpp"
#include "object/object.hpp"
#include "ship/ore_def.hpp"

class mesh_renderer;

constexpr float kAsteroidRespawnSeconds = 300.0f;

struct asteroid_rock: public targetable {
    Vector3 position {};
    Vector3 scale {};
    float yaw_deg = 0.0f;
    float pitch_deg = 0.0f;
    Color albedo { 118, 116, 112, 255 };
    ore_kind ore = ore_kind::iron;
    int reserve = 0;
    int max_reserve = 0;
    float respawn_remaining = 0.0f;
    bool listed = false;

    float radius() const;
    int extract_ore(int amount);
    float reserve_fraction() const;

    target_kind kind() const override { return target_kind::asteroid; }
    bool destroyed() const override { return reserve <= 0; }
    Vector3 aim_point() const override { return position; }
    bool blocks_line(const Vector3& from, const Vector3& to) const override;
    const char* target_name() const override;
    const char* target_type() const override { return "ASTEROID"; }
    float marker_length() const override { return radius() * 2.0f; }
    ship_relation relation() const override { return ship_relation::neutral; }
};

// Only rocks whose reserve differs from max_reserve are recorded; the field's
// seed regenerates everything else, so a save never carries the whole field.
struct asteroid_rock_state {
    int index = 0;
    int reserve = 0;
    // Seconds until a depleted rock refills; -1 marks a legacy save without
    // a timer. 0 means the timer already expired and the rock is full again.
    float respawn_remaining = -1.0f;
};

struct asteroid_field_state {
    std::vector<asteroid_rock_state> changes;
};

// Advances respawn timers stored in a saved field state (offline or inactive
// scenes); expired timers clamp to 0 and refill on restore.
void advance_asteroid_field_state(asteroid_field_state& state, float seconds);

struct asteroid_field_config {
    int rock_count = 220;
    int large_rock_count = 8;
    float inner_radius = 700.0f;
    float outer_radius = 4200.0f;
    float height_range = 520.0f;
    float fragment_fraction = 0.4f;
    float fragment_size_min = 3.0f;
    float fragment_size_max = 13.0f;
    float rock_size_min = 12.0f;
    float rock_size_max = 58.0f;
    float large_radius_min = 1200.0f;
    float large_radius_max = 3800.0f;
    float large_height_range = 240.0f;
    float large_size_min = 180.0f;
    float large_size_max = 340.0f;
};

class asteroid_field: public object {
public:
    asteroid_field(mesh_renderer& renderer, unsigned int seed);
    asteroid_field(mesh_renderer& renderer, unsigned int seed,
                   const asteroid_field_config& config);

    void update(float dt) override;
    void draw(const camera_3d& camera, int window_height) const override;
    void translate(const Vector3& delta) override;
    void set_preview_scale(float scale) override;
    bool blocks_line(const Vector3& from, const Vector3& to) const override;

    const std::vector<asteroid_rock*>& mineable_rocks() const { return targets_; }

    asteroid_field_state export_state() const;
    void export_state(asteroid_field_state& state) const;
    void restore_state(const asteroid_field_state& state);

private:
    mesh_renderer* renderer_;
    const Mesh* rock_;
    float preview_scale_ = 1.0f;
    std::vector<asteroid_rock> rocks_;
    std::vector<asteroid_rock*> targets_;
    std::vector<Matrix> base_transforms_;
};
