#include "scenes/station_interior_scene.hpp"

#include "light_base.hpp"
#include "object/model_object.hpp"
#include "rendering/mesh_renderer.hpp"
#include "ship/ship.hpp"
#include "ship/ship_class.hpp"

namespace {

constexpr const char* kDockBayModel = "assets/models/dock_bay.glb";
constexpr float kDockBayLongest = 480.0f;
constexpr const char* kDefaultShipClass = "corvette_glb";

struct dock_light_spec {
    Vector3 position;
    Vector3 color;
    float intensity;
};

// Kept within the shader's 8-light budget together with the global ambient.
const dock_light_spec kDockLights[] = {
    { { 0.0f, 14.0f, 0.0f }, { 0.80f, 0.88f, 1.00f }, 1.10f },
    { { 52.0f, 58.0f, -20.0f }, { 0.68f, 0.82f, 1.00f }, 0.85f },
    { { -52.0f, 58.0f, -120.0f }, { 0.68f, 0.82f, 1.00f }, 0.80f },
    { { 0.0f, 28.0f, -222.0f }, { 0.55f, 0.72f, 1.00f }, 0.95f },
    { { 96.0f, -4.0f, 60.0f }, { 1.00f, 0.64f, 0.34f }, 0.50f },
    { { -96.0f, -4.0f, 70.0f }, { 0.95f, 0.70f, 0.48f }, 0.42f },
    { { 133.0f, 30.0f, -80.0f }, { 0.98f, 0.74f, 0.52f }, 0.38f },
};

}

station_interior_scene::station_interior_scene(lighting_system& lights,
                                               const std::string& ship_class_id,
                                               const std::string& region,
                                               const std::string& system)
    : game_scene(lights)
    , ship_class_id_(ship_class_id)
    , region_(region)
    , system_(system) {}

void station_interior_scene::build(mesh_renderer& renderer) {
    objects_.add<model_object>(
        renderer, kDockBayModel, kDockBayLongest, Vector3 { 0.0f, 0.0f, 0.0f },
        0.0f);

    for (const dock_light_spec& spec : kDockLights) {
        add_light<point_light>(spec.position, spec.color, spec.intensity);
    }

    const ship_class_def* ship_class = find_ship_class(ship_class_id_.c_str());
    if (!ship_class) {
        ship_class = find_ship_class(kDefaultShipClass);
    }
    if (ship_class) {
        auto& unit = objects_.add<ship>(
            renderer, *ship_class, Vector3 { 0.0f, 0.0f, 0.0f }, 0.0f);
        unit.set_relation(ship_relation::friendly);
        player_ = &unit;
    }
}
