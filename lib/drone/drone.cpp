#include "drone/drone.hpp"

#include <raylib.h>

namespace {

const drone_def kDrones[] = {
    {
        "light_drone", "Light Drone", drone_size::light,
        5.0f, 5.0f,
        170.0f, 260.0f,
        22.0f, 600.0f,
        6.0f, 1.5f,
        120.0f, 80.0f, 60.0f,
        3.0f,
        "assets/models/kenney_space_kit/craft_speederA.glb", 3.0f
    },
    {
        "medium_drone", "Medium Drone", drone_size::medium,
        10.0f, 10.0f,
        110.0f, 170.0f,
        28.0f, 800.0f,
        12.0f, 2.0f,
        260.0f, 180.0f, 120.0f,
        5.0f,
        "assets/models/kenney_space_kit/craft_speederB.glb", 4.5f
    },
    {
        "heavy_drone", "Heavy Drone", drone_size::heavy,
        25.0f, 25.0f,
        70.0f, 110.0f,
        40.0f, 1100.0f,
        28.0f, 2.4f,
        560.0f, 420.0f, 300.0f,
        8.0f,
        "assets/models/kenney_space_kit/craft_speederC.glb", 6.5f
    },
    {
        "mining_drone", "Mining Drone", drone_size::light,
        5.0f, 5.0f,
        140.0f, 220.0f,
        20.0f, 600.0f,
        0.0f, 60.0f,
        100.0f, 70.0f, 50.0f,
        3.0f,
        "assets/models/kenney_space_kit/craft_speederA.glb", 3.0f,
        drone_role::mining, 240.0f, 60.0f
    },
};

constexpr int kDroneCount = int(sizeof(kDrones) / sizeof(kDrones[0]));

}

const drone_def* drone_definitions() {
    return kDrones;
}

int drone_definition_count() {
    return kDroneCount;
}

const drone_def* find_drone(const char* id) {
    if (!id) {
        return nullptr;
    }
    for (int i = 0; i < kDroneCount; i++) {
        if (TextIsEqual(kDrones[i].id, id)) {
            return &kDrones[i];
        }
    }
    return nullptr;
}

const char* drone_size_label(drone_size size) {
    switch (size) {
    case drone_size::light: return "LIGHT";
    case drone_size::medium: return "MEDIUM";
    case drone_size::heavy: return "HEAVY";
    }
    return "DRONE";
}
