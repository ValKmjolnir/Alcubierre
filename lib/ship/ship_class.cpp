#include "ship/ship_class.hpp"

namespace {

const Vector3 kForward { 0.0f, 0.0f, -1.0f };
const Vector3 kUp { 0.0f, 1.0f, 0.0f };
const Vector3 kDown { 0.0f, -1.0f, 0.0f };

std::vector<ship_class_def> build_catalog() {
    return {
        {
            "capsule", "Capsule", ship_size::capsule, 3.0f,
            hull_visual::glb, "assets/models/capsule.glb", 3.0f,
            { 35.0f, 25.0f, 20.0f },
            {},
            60.0f, 6.0f,
            70.0f, 70.0f, 110.0f,
            false, 900.0f, 8.0f, 0.0f, 0.0f,
        },
        {
            "corvette_glb", "Corvette", ship_size::frigate, 15.0f,
            hull_visual::glb, "assets/models/corvette.glb", 15.0f,
            { 600.0f, 800.0f, 900.0f },
            {
                // Socket rings authored in tool/gen/build_corvette.py, converted
                // to hull-local world units (already centred and scaled to 15).
                { { 0.00f, 0.76f, -3.00f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 80.0f },
                { { -0.55f, 0.91f, 1.60f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 80.0f },
                { { 0.55f, 0.91f, 1.60f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 80.0f },
                { { -0.54f, 0.87f, 4.00f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 80.0f },
                { { 0.54f, 0.87f, 4.00f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 80.0f },
                { { -0.64f, -0.87f, 0.80f }, kForward, kDown, weapon_size::small, 180.0f, 0.0f, 70.0f },
                { { 0.64f, -0.87f, 0.80f }, kForward, kDown, weapon_size::small, 180.0f, 0.0f, 70.0f },
            },
            400.0f, 12.0f,
            36.0f, 40.0f, 60.0f,
            true, 620.0f, 40.0f, 10.0f, 10.0f,
        },
        {
            "destroyer", "Destroyer", ship_size::destroyer, 30.0f,
            hull_visual::glb, "assets/models/destroyer.glb", 30.0f,
            { 1000.0f, 1300.0f, 1500.0f },
            {
                { { 0.00f, 1.12f, -4.40f }, kForward, kUp, weapon_size::medium, 180.0f, -10.0f, 80.0f },
                { { 0.00f, 1.46f, 8.40f }, kForward, kUp, weapon_size::medium, 180.0f, -10.0f, 80.0f },
                { { -0.70f, 1.24f, -2.40f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 80.0f },
                { { 0.70f, 1.24f, -2.40f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 80.0f },
                { { -0.55f, 0.99f, -6.20f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 80.0f },
                { { 0.55f, 0.99f, -6.20f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 80.0f },
                { { -0.55f, 1.43f, 10.40f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 80.0f },
                { { 0.55f, 1.43f, 10.40f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 80.0f },
                { { -0.85f, -1.12f, 5.20f }, kForward, kDown, weapon_size::small, 180.0f, 0.0f, 70.0f },
                { { 0.85f, -1.12f, 5.20f }, kForward, kDown, weapon_size::small, 180.0f, 0.0f, 70.0f },
            },
            520.0f, 13.0f,
            32.0f, 34.0f, 48.0f,
            true, 500.0f, 70.0f, 25.0f, 25.0f,
        },
        {
            "cruiser", "Cruiser", ship_size::cruiser, 50.0f,
            hull_visual::glb, "assets/models/cruiser.glb", 50.0f,
            { 2200.0f, 2800.0f, 3200.0f },
            {
                { { -3.95f, 2.24f, 6.56f }, kForward, kUp, weapon_size::medium, 180.0f, -10.0f, 80.0f },
                { { 3.95f, 2.24f, 6.56f }, kForward, kUp, weapon_size::medium, 180.0f, -10.0f, 80.0f },
                { { -1.10f, 1.89f, 15.75f }, kForward, kUp, weapon_size::medium, 180.0f, -10.0f, 80.0f },
                { { 1.10f, 1.89f, 15.75f }, kForward, kUp, weapon_size::medium, 180.0f, -10.0f, 80.0f },
                { { -1.35f, -3.02f, 4.26f }, kForward, kDown, weapon_size::medium, 180.0f, 0.0f, 70.0f },
                { { 1.35f, -3.02f, 4.26f }, kForward, kDown, weapon_size::medium, 180.0f, 0.0f, 70.0f },
                { { 0.00f, 1.10f, -16.01f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 80.0f },
                { { 0.00f, 0.76f, -19.01f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 80.0f },
                { { -3.90f, 2.20f, 3.37f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 80.0f },
                { { 3.90f, 2.20f, 3.37f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 80.0f },
                { { -0.75f, -2.45f, -9.82f }, kForward, kDown, weapon_size::small, 180.0f, 0.0f, 70.0f },
                { { 0.75f, -2.45f, -9.82f }, kForward, kDown, weapon_size::small, 180.0f, 0.0f, 70.0f },
            },
            850.0f, 18.0f,
            27.0f, 27.0f, 38.0f,
            true, 380.0f, 120.0f, 40.0f, 25.0f,
        },
        {
            "battlecruiser", "Battlecruiser", ship_size::battlecruiser, 70.0f,
            hull_visual::glb, "assets/models/battlecruiser.glb", 70.0f,
            { 3600.0f, 4400.0f, 5000.0f },
            {
                { { 0.00f, 2.48f, -7.34f }, kForward, kUp, weapon_size::large, 180.0f, -10.0f, 80.0f },
                { { 0.00f, 3.00f, 21.41f }, kForward, kUp, weapon_size::large, 180.0f, -10.0f, 80.0f },
                { { -1.70f, 2.45f, -10.35f }, kForward, kUp, weapon_size::medium, 180.0f, -10.0f, 80.0f },
                { { 1.70f, 2.45f, -10.35f }, kForward, kUp, weapon_size::medium, 180.0f, -10.0f, 80.0f },
                { { -1.45f, 2.40f, -13.86f }, kForward, kUp, weapon_size::medium, 180.0f, -10.0f, 80.0f },
                { { 1.45f, 2.40f, -13.86f }, kForward, kUp, weapon_size::medium, 180.0f, -10.0f, 80.0f },
                { { -1.40f, -3.26f, 2.37f }, kForward, kDown, weapon_size::medium, 180.0f, 0.0f, 70.0f },
                { { 1.40f, -3.26f, 2.37f }, kForward, kDown, weapon_size::medium, 180.0f, 0.0f, 70.0f },
                { { -1.20f, 2.26f, -17.67f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 80.0f },
                { { 1.20f, 2.26f, -17.67f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 80.0f },
                { { -1.10f, 3.01f, 24.92f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 80.0f },
                { { 1.10f, 3.01f, 24.92f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 80.0f },
            },
            1200.0f, 24.0f,
            23.0f, 21.0f, 30.0f,
            true, 310.0f, 180.0f, 50.0f, 25.0f,
        },
        {
            "battleship", "Battleship", ship_size::battleship, 100.0f,
            hull_visual::glb, "assets/models/battleship.glb", 100.0f,
            { 6000.0f, 7500.0f, 9000.0f },
            {
                { { -6.66f, 2.51f, 3.06f }, kForward, kUp, weapon_size::large, 180.0f, -10.0f, 80.0f },
                { { 6.66f, 2.51f, 3.06f }, kForward, kUp, weapon_size::large, 180.0f, -10.0f, 80.0f },
                { { -6.66f, 2.51f, 17.57f }, kForward, kUp, weapon_size::large, 180.0f, -10.0f, 80.0f },
                { { 6.66f, 2.51f, 17.57f }, kForward, kUp, weapon_size::large, 180.0f, -10.0f, 80.0f },
                { { 0.00f, 2.71f, -11.96f }, kForward, kUp, weapon_size::medium, 180.0f, -10.0f, 80.0f },
                { { 0.00f, 2.71f, 21.08f }, kForward, kUp, weapon_size::medium, 180.0f, -10.0f, 80.0f },
                { { -2.50f, -3.79f, 4.56f }, kForward, kDown, weapon_size::large, 180.0f, 0.0f, 70.0f },
                { { 2.50f, -3.79f, 4.56f }, kForward, kDown, weapon_size::large, 180.0f, 0.0f, 70.0f },
                { { -1.60f, 2.31f, -28.18f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 80.0f },
                { { 1.60f, 2.31f, -28.18f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 80.0f },
                { { -1.60f, 2.71f, 24.28f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 80.0f },
                { { 1.60f, 2.71f, 24.28f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 80.0f },
                { { -1.60f, 2.71f, -14.96f }, kForward, kDown, weapon_size::small, 180.0f, 0.0f, 70.0f },
                { { 1.60f, 2.71f, -14.96f }, kForward, kDown, weapon_size::small, 180.0f, 0.0f, 70.0f },
            },
            1800.0f, 32.0f,
            19.0f, 16.0f, 22.0f,
            true, 240.0f, 300.0f, 75.0f, 25.0f,
        },
        {
            "carrier", "Carrier", ship_size::carrier, 200.0f,
            hull_visual::glb, "assets/models/carrier.glb", 200.0f,
            { 9000.0f, 12000.0f, 14000.0f },
            {
                { { -4.60f, 4.42f, -71.40f }, kForward, kUp, weapon_size::large, 180.0f, -10.0f, 80.0f },
                { { 4.60f, 4.42f, -71.40f }, kForward, kUp, weapon_size::large, 180.0f, -10.0f, 80.0f },
                { { -5.00f, 4.03f, 71.40f }, kForward, kUp, weapon_size::large, 180.0f, -10.0f, 80.0f },
                { { 5.00f, 4.03f, 71.40f }, kForward, kUp, weapon_size::large, 180.0f, -10.0f, 80.0f },
                { { -8.00f, -9.98f, 14.00f }, kForward, kDown, weapon_size::large, 180.0f, 0.0f, 70.0f },
                { { 8.00f, -9.98f, 14.00f }, kForward, kDown, weapon_size::large, 180.0f, 0.0f, 70.0f },
                { { -3.40f, 5.54f, -55.50f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 80.0f },
                { { 3.40f, 5.54f, -55.50f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 80.0f },
                { { -19.40f, 2.62f, -21.10f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 80.0f },
                { { 19.40f, 2.62f, -21.10f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 80.0f },
                { { -2.40f, -7.68f, -54.00f }, kForward, kDown, weapon_size::small, 180.0f, 0.0f, 70.0f },
                { { 2.40f, -7.68f, -54.00f }, kForward, kDown, weapon_size::small, 180.0f, 0.0f, 70.0f },
            },
            2600.0f, 40.0f,
            16.0f, 12.0f, 15.0f,
            true, 160.0f, 600.0f, 150.0f, 50.0f,
        },
        {
            "dreadnought", "Dreadnought", ship_size::dreadnought, 300.0f,
            hull_visual::glb, "assets/models/dreadnought.glb", 300.0f,
            { 14000.0f, 18000.0f, 22000.0f },
            {
                { { 0.00f, 11.63f, -92.95f }, kForward, kUp, weapon_size::capital, 180.0f, -10.0f, 80.0f },
                { { 0.00f, 12.23f, 55.62f }, kForward, kUp, weapon_size::capital, 180.0f, -10.0f, 80.0f },
                { { -15.51f, 6.43f, -42.93f }, kForward, kUp, weapon_size::large, 180.0f, -10.0f, 80.0f },
                { { 15.51f, 6.43f, -42.93f }, kForward, kUp, weapon_size::large, 180.0f, -10.0f, 80.0f },
                { { -15.51f, 6.43f, 44.11f }, kForward, kUp, weapon_size::large, 180.0f, -10.0f, 80.0f },
                { { 15.51f, 6.43f, 44.11f }, kForward, kUp, weapon_size::large, 180.0f, -10.0f, 80.0f },
                { { -7.20f, -9.38f, 8.09f }, kForward, kDown, weapon_size::large, 180.0f, 0.0f, 70.0f },
                { { 7.20f, -9.38f, 8.09f }, kForward, kDown, weapon_size::large, 180.0f, 0.0f, 70.0f },
                { { -12.61f, 6.83f, -79.95f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 80.0f },
                { { 12.61f, 6.83f, -79.95f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 80.0f },
                { { -12.61f, 6.83f, 70.12f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 80.0f },
                { { 12.61f, 6.83f, 70.12f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 80.0f },
            },
            3200.0f, 50.0f,
            13.0f, 9.0f, 12.0f,
            true, 130.0f, 900.0f, 100.0f, 50.0f,
        },
        {
            "supercarrier", "Supercarrier", ship_size::supercarrier, 600.0f,
            hull_visual::glb, "assets/models/supercarrier.glb", 600.0f,
            { 32000.0f, 42000.0f, 50000.0f },
            {
                { { 0.00f, 8.40f, -257.96f }, kForward, kUp, weapon_size::capital, 180.0f, -10.0f, 80.0f },
                { { 0.00f, 8.40f, 212.01f }, kForward, kUp, weapon_size::capital, 180.0f, -10.0f, 80.0f },
                { { -15.80f, 15.60f, -200.96f }, kForward, kUp, weapon_size::large, 180.0f, -10.0f, 80.0f },
                { { 15.80f, 15.60f, -200.96f }, kForward, kUp, weapon_size::large, 180.0f, -10.0f, 80.0f },
                { { -15.80f, 15.60f, 162.01f }, kForward, kUp, weapon_size::large, 180.0f, -10.0f, 80.0f },
                { { 15.80f, 15.60f, 162.01f }, kForward, kUp, weapon_size::large, 180.0f, -10.0f, 80.0f },
                { { -16.50f, -28.80f, 40.02f }, kForward, kDown, weapon_size::large, 180.0f, 0.0f, 70.0f },
                { { 16.50f, -28.80f, 40.02f }, kForward, kDown, weapon_size::large, 180.0f, 0.0f, 70.0f },
                { { -5.80f, 12.41f, -222.96f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 80.0f },
                { { 5.80f, 12.41f, -222.96f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 80.0f },
                { { -36.20f, 0.60f, -90.97f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 80.0f },
                { { 36.20f, 0.60f, -90.97f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 80.0f },
                { { -6.00f, 12.06f, 183.01f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 80.0f },
                { { 6.00f, 12.06f, 183.01f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 80.0f },
            },
            5000.0f, 68.0f,
            11.0f, 7.0f, 8.0f,
            true, 100.0f, 1800.0f, 250.0f, 50.0f,
        },
        {
            "titan_blockout", "Titan", ship_size::titan, 1000.0f,
            hull_visual::glb, "assets/models/titan.glb", 1000.0f,
            { 180000.0f, 240000.0f, 300000.0f },
            {
                // Sockets authored in tool/gen/build_titan.py, already converted to
                // hull-local world units (centred, scaled to 1000).  The model
                // is re-centred on its bounds, so re-copy this table whenever
                // the hull's bounding box changes.
                { { 0.00f, 9.35f, -299.00f }, kForward, kUp, weapon_size::capital, 180.0f, -10.0f, 80.0f },
                { { 0.00f, 16.15f, -157.00f }, kForward, kUp, weapon_size::capital, 180.0f, -10.0f, 80.0f },
                { { 0.00f, 32.15f, 301.00f }, kForward, kUp, weapon_size::capital, 180.0f, -10.0f, 80.0f },
                { { -34.00f, -36.35f, 70.00f }, kForward, kDown, weapon_size::large, 180.0f, 0.0f, 70.0f },
                { { 34.00f, -36.35f, 70.00f }, kForward, kDown, weapon_size::large, 180.0f, 0.0f, 70.0f },
                { { -52.00f, 26.75f, -36.00f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 75.0f },
                { { 52.00f, 26.75f, -36.00f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 75.0f },
                { { -52.00f, 26.95f, 126.00f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 75.0f },
                { { 52.00f, 26.95f, 126.00f }, kForward, kUp, weapon_size::small, 180.0f, -10.0f, 75.0f },
            },
            6500.0f, 85.0f,
            10.0f, 4.0f, 6.0f,
            true, 80.0f, 3000.0f, 300.0f, 50.0f,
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

bool ship_size_is_capital(ship_size size) {
    return static_cast<int>(size) >= static_cast<int>(ship_size::carrier);
}
