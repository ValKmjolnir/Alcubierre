#include <raylib.h>

#include <algorithm>
#include <cstdlib>
#include <sstream>
#include <string>
#include <vector>

#include "save/save.hpp"
#include "utils/game_config.hpp"

namespace {

const char* kConfigFile = "settings.ini";

std::string config_path() {
    return save_file_path(kConfigFile);
}

bool parse_bool(const std::string& value, bool* out) {
    if (value == "1" || value == "true") {
        *out = true;
        return true;
    }
    if (value == "0" || value == "false") {
        *out = false;
        return true;
    }
    return false;
}

bool supported_resolution(int width, int height) {
    return (width == 640 && height == 360)
        || (width == 800 && height == 400)
        || (width == 1280 && height == 720)
        || (width == 1600 && height == 800)
        || (width == 1920 && height == 1080);
}

bool parse_int(const std::string& value, int* out) {
    if (value.empty()) {
        return false;
    }
    char* end = nullptr;
    const long parsed = std::strtol(value.c_str(), &end, 10);
    if (!end || *end != '\0') {
        return false;
    }
    if (parsed < -2147483647L || parsed > 2147483647L) {
        return false;
    }
    *out = static_cast<int>(parsed);
    return true;
}

}

game_config& game_config::singleton() {
    static game_config instance;
    return instance;
}

void game_config::reset_to_defaults() {
    should_exit = false;
    enable_grid_draw = false;
    enable_debug_hud = false;
    show_fps = false;
    enable_target_list = false;
    enable_bloom = true;
    enable_fxaa = true;
    max_fps = 80;
    black_hole_quality = 4;
    camera_inertia = 10;
    ssaa_scale = 125;
    window_width = 1600;
    window_height = 800;
    last_save_slot = -1;
}

void game_config::load() {
    reset_to_defaults();
    std::vector<uint8_t> bytes;
    if (!save_read_file(config_path(), bytes)) {
        return;
    }
    const std::string text(bytes.begin(), bytes.end());
    std::istringstream stream(text);
    std::string line;
    int loaded_width = window_width;
    int loaded_height = window_height;
    while (std::getline(stream, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.empty() || line[0] == '#') {
            continue;
        }
        const size_t split = line.find('=');
        if (split == std::string::npos) {
            continue;
        }
        const std::string key = line.substr(0, split);
        const std::string value = line.substr(split + 1);
        bool flag = false;
        int number = 0;
        if (key == "enable_grid_draw" && parse_bool(value, &flag)) {
            enable_grid_draw = flag;
        } else if (key == "enable_debug_hud"
                   && parse_bool(value, &flag)) {
            enable_debug_hud = flag;
        } else if (key == "show_fps" && parse_bool(value, &flag)) {
            show_fps = flag;
        } else if (key == "enable_target_list"
                   && parse_bool(value, &flag)) {
            enable_target_list = flag;
        } else if (key == "enable_bloom" && parse_bool(value, &flag)) {
            enable_bloom = flag;
        } else if (key == "enable_fxaa" && parse_bool(value, &flag)) {
            enable_fxaa = flag;
        } else if (key == "max_fps" && parse_int(value, &number)) {
            max_fps = std::clamp(number, 10, 240);
        } else if (key == "black_hole_quality"
                   && parse_int(value, &number)) {
            black_hole_quality = std::clamp(number, 2, 4);
        } else if (key == "camera_inertia"
                   && parse_int(value, &number)) {
            camera_inertia = std::clamp(number, 0, 20);
        } else if (key == "ssaa_scale" && parse_int(value, &number)) {
            ssaa_scale = std::clamp(number, 100, 200);
        } else if (key == "window_width" && parse_int(value, &number)) {
            loaded_width = number;
        } else if (key == "window_height" && parse_int(value, &number)) {
            loaded_height = number;
        } else if (key == "last_save_slot"
                   && parse_int(value, &number)) {
            if (number >= 0 && number < kSaveSlotCount) {
                last_save_slot = number;
            } else {
                last_save_slot = -1;
            }
        }
    }
    if (supported_resolution(loaded_width, loaded_height)) {
        window_width = loaded_width;
        window_height = loaded_height;
    }
}

void game_config::save() const {
    std::ostringstream out;
    out << "enable_grid_draw=" << (enable_grid_draw ? 1 : 0) << '\n';
    out << "enable_debug_hud=" << (enable_debug_hud ? 1 : 0) << '\n';
    out << "show_fps=" << (show_fps ? 1 : 0) << '\n';
    out << "enable_target_list=" << (enable_target_list ? 1 : 0) << '\n';
    out << "enable_bloom=" << (enable_bloom ? 1 : 0) << '\n';
    out << "enable_fxaa=" << (enable_fxaa ? 1 : 0) << '\n';
    out << "max_fps=" << max_fps << '\n';
    out << "black_hole_quality=" << black_hole_quality << '\n';
    out << "camera_inertia=" << camera_inertia << '\n';
    out << "ssaa_scale=" << ssaa_scale << '\n';
    out << "window_width=" << window_width << '\n';
    out << "window_height=" << window_height << '\n';
    out << "last_save_slot=" << last_save_slot << '\n';
    const std::string text = out.str();
    const std::vector<uint8_t> bytes(text.begin(), text.end());
    save_write_file(config_path(), bytes);
}

void game_config::set_should_exit(bool flag) {
    should_exit = flag;
}

void game_config::set_enable_grid_draw(bool flag) {
    enable_grid_draw = flag;
    save();
}

void game_config::set_enable_debug_hud(bool flag) {
    enable_debug_hud = flag;
    save();
}

void game_config::set_show_fps(bool flag) {
    show_fps = flag;
    save();
}

void game_config::set_enable_target_list(bool flag) {
    enable_target_list = flag;
    save();
}

void game_config::set_enable_bloom(bool flag) {
    enable_bloom = flag;
    save();
}

void game_config::set_enable_fxaa(bool flag) {
    enable_fxaa = flag;
    save();
}

void game_config::set_max_fps(int fps) {
    max_fps = fps;
    SetTargetFPS(max_fps);
    save();
}

void game_config::set_black_hole_quality(int quality) {
    if (quality < 2) {
        quality = 2;
    }
    if (quality > 4) {
        quality = 4;
    }
    black_hole_quality = quality;
    save();
}

void game_config::set_ssaa_scale(int percent) {
    if (percent < 100) {
        percent = 100;
    }
    if (percent > 200) {
        percent = 200;
    }
    ssaa_scale = percent;
    save();
}

void game_config::set_camera_inertia(int inertia) {
    if (inertia < 0) {
        inertia = 0;
    }
    if (inertia > 20) {
        inertia = 20;
    }
    camera_inertia = inertia;
    save();
}

void game_config::set_resolution(int width, int height) {
    if (width < 320 || height < 200) {
        return;
    }
    window_width = std::clamp(width, 320, 7680);
    window_height = std::clamp(height, 200, 4320);
    save();
}

void game_config::set_last_save_slot(int slot) {
    if (slot < 0 || slot >= kSaveSlotCount) {
        slot = -1;
    }
    if (last_save_slot == slot) {
        return;
    }
    last_save_slot = slot;
    save();
}
