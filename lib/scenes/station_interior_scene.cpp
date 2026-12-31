#include "scenes/station_interior_scene.hpp"

#include <cmath>

#include "light_base.hpp"
#include "object/model_object.hpp"
#include "rendering/mesh_renderer.hpp"
#include "ship/ship.hpp"
#include "ship/ship_class.hpp"

namespace {

constexpr const char* kDockBayModel = "assets/models/dock_bay.glb";
constexpr float kDockBayLongest = 600.0f;
constexpr float kBerthPedestalTopY = -60.02f;
constexpr float kBerthShipClearanceY = 8.0f;
constexpr const char* kDefaultShipClass = "corvette_glb";
constexpr float kBerthClearHalfWidth = 180.0f;
constexpr float kBerthClearHalfLength = 260.0f;
constexpr float kBerthClearHeight = 185.0f;

struct dock_light_spec {
    Vector3 position;
    Vector3 color;
    float intensity;
};

// Kept within the shader's 8-light budget together with the global ambient.
const dock_light_spec kDockLights[] = {
    { { 0.0f, -35.0f, 0.0f }, { 0.80f, 0.88f, 1.00f }, 1.05f },
    { { 0.0f, 43.0f, 0.0f }, { 0.70f, 0.84f, 1.00f }, 0.95f },
    { { 150.0f, 63.0f, -90.0f }, { 0.66f, 0.80f, 1.00f }, 0.85f },
    { { -150.0f, 55.0f, 150.0f }, { 0.66f, 0.80f, 1.00f }, 0.80f },
    { { 0.0f, 13.0f, -268.0f }, { 0.55f, 0.72f, 1.00f }, 0.95f },
    { { 102.0f, -57.0f, 60.0f }, { 1.00f, 0.64f, 0.34f }, 0.50f },
    { { -102.0f, -57.0f, -70.0f }, { 0.95f, 0.70f, 0.48f }, 0.42f },
};

}

station_interior_scene::station_interior_scene(lighting_system& lights,
                                               const player_ship_state& player_state,
                                               const std::string& region,
                                               const std::string& system,
                                               bool with_player_ship)
    : game_scene(lights)
    , player_state_(player_state)
    , region_(region)
    , system_(system)
    , with_player_ship_(with_player_ship) {}

void station_interior_scene::build(mesh_renderer& renderer) {
    objects_.add<model_object>(
        renderer, kDockBayModel, kDockBayLongest, Vector3 { 0.0f, 0.0f, 0.0f },
        0.0f);

    for (const dock_light_spec& spec : kDockLights) {
        add_light<point_light>(spec.position, spec.color, spec.intensity);
    }

    if (!with_player_ship_) {
        return;
    }

    const ship_class_def* ship_class =
        find_ship_class(player_state_.class_id.c_str());
    if (!ship_class) {
        ship_class = find_ship_class(kDefaultShipClass);
    }
    if (ship_class) {
        auto& unit = objects_.add<ship>(
            renderer, *ship_class, Vector3 { 0.0f, 0.0f, 0.0f }, 0.0f);
        unit.apply_loadout(player_state_.weapons);
        if (player_state_.has_runtime) {
            unit.restore_runtime_state(player_state_.runtime);
        }
        Vector3 half_extents {};
        if (unit.hull_half_extents(half_extents)) {
            float scale = 1.0f;
            if (half_extents.x > 1e-3f) {
                scale = fminf(scale, kBerthClearHalfWidth / half_extents.x);
            }
            if (half_extents.z > 1e-3f) {
                scale = fminf(scale, kBerthClearHalfLength / half_extents.z);
            }
            if (half_extents.y > 1e-3f) {
                scale = fminf(scale, kBerthClearHeight / (2.0f * half_extents.y));
            }
            display_scale_ = fmaxf(0.01f, fminf(scale, 1.0f));
            unit.set_position(Vector3 {
                0.0f,
                kBerthPedestalTopY + half_extents.y * display_scale_
                    + kBerthShipClearanceY,
                0.0f });
            unit.set_preview_scale(display_scale_);
        }
        unit.set_relation(ship_relation::friendly);
        player_ = &unit;
    }
}
