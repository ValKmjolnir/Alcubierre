#include <raylib.h>

#include "ui/menu.hpp"
#include "ui/ui_metrics.hpp"
#include "window.hpp"

menu::menu(game_window& window) :
    window(window),
    panel(0, 0, 480, 800, Color { 0, 0, 0, 150 }) {}

void menu::add_new_button(int x,
                          int y,
                          int width,
                          int height,
                          button_operation op,
                          const char* text,
                          config_set_funcptr cb) {
    panel.add_new_button(x, y, width, height, op, text, cb);
}

void menu::add_back_button(int x, int y, int width, int height, const char* text) {
    button& back = panel.add_new_button(
        x, y, width, height, button_operation::NONE, text, nullptr);
    back.set_action([this] { set_show_menu(false); });
}

button* menu::add_action_button(int x,
                                int y,
                                int width,
                                int height,
                                const char* text,
                                std::function<void()> action) {
    button& target = panel.add_new_button(
        x, y, width, height, button_operation::NONE, text, nullptr);
    target.set_action(std::move(action));
    return &target;
}

void menu::add_new_checkbox(int x,
                            int y,
                            int size,
                            config_get_funcptr gf,
                            config_set_funcptr cf) {
    panel.add_new_checkbox(x, y, size, gf, cf);
}

void menu::add_new_slider(int x,
                          int y,
                          int width,
                          int height,
                          int min_value,
                          int max_value,
                          config_get_int_funcptr gf,
                          config_set_int_funcptr cf) {
    panel.add_new_slider(x, y, width, height, min_value, max_value, gf, cf);
}

void menu::add_new_textbox(int x,
                           int y,
                           int width,
                           int height,
                           int fontsize,
                           Color color,
                           const char* text) {
    panel.add_new_textbox(x, y, width, height, fontsize, color, text);
}

void menu::add_new_selector(int x,
                            int y,
                            int width,
                            int height,
                            const resolution_option* options,
                            int option_count) {
    panel.add_new_selector(x, y, width, height, options, option_count, &window);
}

void menu::add_new_int_selector(int x,
                                int y,
                                int width,
                                int height,
                                const int_option* options,
                                int option_count,
                                config_get_int_funcptr gf,
                                config_set_int_funcptr cf) {
    panel.add_new_int_selector(x, y, width, height, options, option_count, gf, cf);
}

void menu::check_mouse_press() {
    panel.update_input();
}

void menu::reset() {
    panel.clear_children();
    panel.cancel_input();
    panel.move_to(0, 0);
}

void menu::draw(bool accept_input, int top, int bottom) {
    if (!show_menu_) {
        return;
    }

    const ui_metrics& m = ui_metrics_current();
    int panel_width = int(window.width() * 0.31f);
    if (panel_width < m.menu_min_width) {
        panel_width = m.menu_min_width;
    }
    const int panel_height = panel_height_ < window.height()
        ? panel_height_
        : window.height();
    int area_top = top > 0 ? top : 0;
    int area_bottom = bottom > area_top ? bottom : window.height();
    int area_height = area_bottom - area_top;
    if (area_height < panel_height) {
        area_height = panel_height;
    }
    panel.set_size(panel_width, panel_height);
    panel.move_to((window.width() - panel_width) / 2,
                  area_top + (area_height - panel_height) / 2);

    if (accept_input) {
        check_mouse_press();
    }
    panel.draw();
}

void menu::set_show_menu(bool flag) {
    show_menu_ = flag;
    if (!show_menu_) {
        panel.cancel_input();
    }
}

bool menu::on_escape() {
    if (!show_menu_) {
        return false;
    }
    set_show_menu(false);
    return true;
}
