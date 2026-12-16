#include "scenes/station_interior_scene.hpp"

#include "light_base.hpp"
#include "object/model_object.hpp"
#include "rendering/mesh_renderer.hpp"
#include "ship/ship.hpp"
#include "ship/ship_class.hpp"

namespace {

constexpr const char* kDockBayModel = "assets/models/dock_bay.glb";
constexpr float kDockBayLongest = 48.0f;
constexpr const char* kDefaultShipClass = "corvette_glb";

struct dock_light_spec {
    Vector3 position;
    Vector3 color;
    float intensity;
};

// Kept within the shader's 8-light budget together with the global ambient.
const dock_light_spec kDockLights[] = {
    { { 0.0f, 9.2f, 0.0f }, { 0.80f, 0.88f, 1.00f }, 1.15f },
    { { -3.9f, 9.3f, -8.0f }, { 0.68f, 0.82f, 1.00f }, 0.90f },
    { { 3.9f, 9.3f, 7.5f }, { 0.68f, 0.82f, 1.00f }, 0.85f },
    { { 0.0f, 6.2f, -18.5f }, { 0.55f, 0.72f, 1.00f }, 0.90f },
    { { 11.5f, -3.4f, -17.2f }, { 1.00f, 0.62f, 0.32f }, 0.45f },
    { { -11.0f, -2.0f, -2.0f }, { 0.95f, 0.72f, 0.50f }, 0.40f },
};

}

station_interior_scene::station_interior_scene(lighting_system& lights,
                                               const std::string& ship_class_id)
    : game_scene(lights)
    , ship_class_id_(ship_class_id) {}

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
