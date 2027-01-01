#include <cstdio>

#include "ui/debug_window.hpp"
#include "utils/game_config.hpp"
#include "window.hpp"

debug_window::debug_window(game_window& window) :
    panel(window.width() - 400, 40, 380, 304, Color { 8, 12, 18, 215 }),
    window(window) {
    panel.set_title("Debug");
    panel.set_draggable(true);
    panel.set_avoid_left_hud(true);
    panel.set_border(Color { 0x00, 0xdd, 0xff, 150 });
    panel.set_closable(true);

    fps_ = &panel.add_new_textbox(12, 36, 200, 20, 16, WHITE, "");
    warp_ = &panel.add_new_textbox(12, 58, 350, 20, 16, WHITE, "");
    velocity_ = &panel.add_new_textbox(12, 80, 350, 20, 16, WHITE, "");
    camera_ = &panel.add_new_textbox(12, 102, 350, 20, 16, WHITE, "");
    timings_ = &panel.add_new_textbox(12, 124, 356, 168, 16, WHITE, "");
}

void debug_window::update(float beta,
                          const Vector3& cam_forward,
                          const std::unordered_map<std::string, double>& timings) {
    char buf[512];

    const int fps = GetFPS();
    snprintf(buf, sizeof(buf), "%d FPS", fps);
    fps_->set_text(buf);
    fps_->set_color(fps > 0 ? GREEN : RED);

    snprintf(buf, sizeof(buf), "Warp: %.2f | Beta (v/c): %.3f",
             window.get_warp_renderer().get_warp_factor(), beta);
    warp_->set_text(buf);

    const auto vel = window.get_warp_renderer().get_velocity();
    snprintf(buf, sizeof(buf), "Velocity: %.2f,%.2f,%.2f", vel.x, vel.y, vel.z);
    velocity_->set_text(buf);

    snprintf(buf, sizeof(buf), "Camera: %.2f,%.2f,%.2f",
             cam_forward.x, cam_forward.y, cam_forward.z);
    camera_->set_text(buf);

    if (timings.empty()) {
        timings_->set_text("Pass timings: (none)");
        return;
    }

    std::string text = "Pass timings (ms):";
    double total = 0.0;
    char line[96];
    for (const auto& [name, ms] : timings) {
        snprintf(line, sizeof(line), "\n  %s: %.2f", name.c_str(), ms);
        text += line;
        total += ms;
    }
    snprintf(line, sizeof(line), "\n  Total: %.2f ms", total);
    text += line;
    timings_->set_text(text);
}

void debug_window::draw() {
    panel.clamp_inside_screen();
    panel.update_input();
    if (panel.take_close_request()) {
        game_config::singleton().set_enable_debug_hud(false);
        panel.set_visible(false);
    }
    panel.draw();
}
