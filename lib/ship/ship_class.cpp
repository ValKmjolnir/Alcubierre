#include "ship/ship_class.hpp"

namespace {

const Vector3 kForward { 0.0f, 0.0f, -1.0f };
const Vector3 kUp { 0.0f, 1.0f, 0.0f };
const Vector3 kDown { 0.0f, -1.0f, 0.0f };

std::vector<ship_class_def> build_catalog() {
    return {
        {
            "corvette_glb", "Corvette", ship_size::frigate, 15.0f,
            hull_visual::glb, "assets/models/ship_py.glb", 15.0f,
            { 600.0f, 800.0f, 900.0f },
            {
                // Socket rings authored in tool/gen/build_ship.py, converted to
                // hull-local world units (already centred and scaled to 15).
                { { 0.0f, 0.62f, -3.88f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 80.0f },
                { { 0.0f, 0.99f, -0.30f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 80.0f },
                { { 0.0f, 0.94f, 3.87f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 80.0f },
                { { -1.25f, 0.57f, 0.49f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 80.0f },
                { { 1.25f, 0.57f, 0.49f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 80.0f },
                { { -0.34f, -0.82f, -3.48f }, kForward, kDown, weapon_size::small, 180.0f, 0.0f, 70.0f },
                { { 0.34f, -0.82f, -3.48f }, kForward, kDown, weapon_size::small, 180.0f, 0.0f, 70.0f },
            },
            400.0f, 12.0f,
            36.0f, 40.0f, 60.0f,
        },
        {
            "titan_blockout", "Titan", ship_size::titan, 1000.0f,
            hull_visual::glb, "assets/models/titan_py.glb", 1000.0f,
            { 180000.0f, 240000.0f, 300000.0f },
            {
                // Sockets authored in tool/gen/build_titan.py, already converted to
                // hull-local world units (centred, scaled to 1000).  The model
                // is re-centred on its bounds, so re-copy this table whenever
                // the hull's bounding box changes.
                { { 0.0f, 26.5f, -320.0f }, kForward, kUp, weapon_size::capital, 180.0f, -10.0f, 80.0f },
                { { 0.0f, 35.5f, -28.0f }, kForward, kUp, weapon_size::capital, 180.0f, -10.0f, 80.0f },
                { { 0.0f, 38.5f, 250.0f }, kForward, kUp, weapon_size::capital, 180.0f, -10.0f, 80.0f },
                { { -26.0f, -42.5f, 40.0f }, kForward, kDown, weapon_size::large, 180.0f, 0.0f, 70.0f },
                { { 26.0f, -42.5f, 40.0f }, kForward, kDown, weapon_size::large, 180.0f, 0.0f, 70.0f },
                { { -26.0f, 27.0f, -202.0f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 75.0f },
                { { 26.0f, 27.0f, -202.0f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 75.0f },
                { { -26.0f, 30.0f, 182.0f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 75.0f },
                { { 26.0f, 30.0f, 182.0f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 75.0f },
            },
            6500.0f, 85.0f,
            10.0f, 4.0f, 6.0f,
        },
    };
}

const std::vector<ship_class_def>& catalog() {
    static const std::vector<ship_class_def> classes = build_catalog();
    return classes;
}

} // namespace

const ship_class_def* ship_class_catalog() {
    return catalog().data();
}

int ship_class_catalog_size() {
    return static_cast<int>(catalog().size());
}

const ship_class_def* find_ship_class(const char* id) {
    for (const auto& cls : catalog()) {
        if (TextIsEqual(cls.id, id)) {
            return &cls;
        }
    }
    return nullptr;
}
