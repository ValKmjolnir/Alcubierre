#pragma once

#include <functional>

#include "ui/modal_stack.hpp"
#include "ui/ui_window.hpp"

class game_window;

class menu: public modal_layer {
private:
    game_window& window;
    ui_window panel;
    int panel_height_ = 228;
    bool show_menu_ = false;

public:
    menu(game_window& window);
    void add_new_button(int x,
                        int y,
                        int width,
                        int height,
                        button_operation op,
                        const char* text,
                        config_set_funcptr cb);
    void add_back_button(int x, int y, int width, int height, const char* text);
    button* add_action_button(int x,
                              int y,
                              int width,
                              int height,
                              const char* text,
                              std::function<void()> action);
    void add_new_checkbox(int x,
                          int y,
                          int size,
                          config_get_funcptr gf,
                          config_set_funcptr cf);
    void add_new_slider(int x,
                        int y,
                        int width,
                        int height,
                        int min_value,
                        int max_value,
                        config_get_int_funcptr gf,
                        config_set_int_funcptr cf);
    void add_new_textbox(int x,
                         int y,
                         int width,
                         int height,
                         int fontsize,
                         Color color,
                         const char* text);
    void add_new_selector(int x,
                          int y,
                          int width,
                          int height,
                          const resolution_option* options,
                          int option_count);
    void add_new_int_selector(int x,
                              int y,
                              int width,
                              int height,
                              const int_option* options,
                              int option_count,
                              config_get_int_funcptr gf,
                              config_set_int_funcptr cf);

    void check_mouse_press();
    void reset();
    void set_theme(ui_theme theme) { panel.set_theme(theme); }
    void set_panel_height(int height) { panel_height_ = height; }
    void draw(bool accept_input = true, int top = 0, int bottom = -1);
    void set_show_menu(bool flag);
    bool get_show_menu() const { return show_menu_; }

    bool visible() const override { return show_menu_; }
    bool on_escape() override;
};
