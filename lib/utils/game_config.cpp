#include <raylib.h>

#include "utils/game_config.hpp"

game_config& game_config::singleton() {
    static game_config instance;
    return instance;
}

void game_config::set_should_exit(bool flag) {
    should_exit = flag;
}

void game_config::set_enable_grid_draw(bool flag) {
    enable_grid_draw = flag;
}

void game_config::set_enable_debug_hud(bool flag) {
    enable_debug_hud = flag;
}

void game_config::set_show_fps(bool flag) {
    show_fps = flag;
}

void game_config::set_enable_target_list(bool flag) {
    enable_target_list = flag;
}

void game_config::set_enable_bloom(bool flag) {
    enable_bloom = flag;
}

void game_config::set_enable_fxaa(bool flag) {
    enable_fxaa = flag;
}

void game_config::set_max_fps(int fps) {
    max_fps = fps;
    SetTargetFPS(max_fps);
}

void game_config::set_black_hole_quality(int quality) {
    if (quality < 2) {
        quality = 2;
    }
    if (quality > 4) {
        quality = 4;
    }
    black_hole_quality = quality;
}

void game_config::set_ssaa_scale(int percent) {
    if (percent < 100) {
        percent = 100;
    }
    if (percent > 200) {
        percent = 200;
    }
    ssaa_scale = percent;
}

void game_config::set_camera_inertia(int inertia) {
    if (inertia < 0) {
        inertia = 0;
    }
    if (inertia > 20) {
        inertia = 20;
    }
    camera_inertia = inertia;
}
