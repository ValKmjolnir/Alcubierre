#pragma once

#include <raylib.h>

// GPU resources shared by every projectile: one shader, one billboard quad and
// one material, plus the uniform locations resolved once.
struct projectile_visual {
    Shader shader {};
    Mesh mesh {};
    Material material {};
    bool ready = false;

    int loc_color = -1;
    int loc_intensity = -1;
    int loc_core_frac = -1;
    int loc_streak_axis = -1;
    int loc_side_axis = -1;
    int loc_half_length = -1;
    int loc_half_width = -1;
    int loc_position = -1;
    int loc_age = -1;
    int loc_lifetime = -1;
};

// Beams draw through an immediate-mode cylinder, so they only share the shader.
struct beam_visual {
    Shader shader {};
    bool ready = false;

    int loc_color = -1;
    int loc_intensity = -1;
    int loc_pulse = -1;
};

// Built on the first request (weapon mounts ask while the scene is built) and
// torn down by unload() before the window closes the GL context.
class effect_visuals {
public:
    static const projectile_visual& projectile();
    static const beam_visual& beam();
    static void unload();
};
