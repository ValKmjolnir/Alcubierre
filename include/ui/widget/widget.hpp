#pragma once

#include "ui/ui_theme.hpp"

class widget {
protected:
    bool mouse_pressed = false;
    ui_theme theme_ = ui_theme::game;

public:
    virtual ~widget() = default;
    void set_theme(ui_theme theme) { theme_ = theme; }
    ui_theme get_theme() const { return theme_; }
    virtual bool is_hovered(int, int) const { return false; }
    // True for widgets whose drag owns the mouse until release, e.g. a slider
    // that keeps tracking the cursor after it leaves the track.
    virtual bool commits_outside_release() const { return false; }
    virtual void mouse_press_call_back() {}
    virtual void mouse_release_call_back() {}
    virtual void draw() {}
    virtual void move(int dx, int dy) {}
    void handle_mouse_press() {
        mouse_pressed = true;
        mouse_press_call_back();
    }
    void handle_mouse_release() {
        mouse_pressed = false;
        mouse_release_call_back();
    }
    // Drop a press without running the callback (menu closed mid-press)
    void cancel_mouse_press() { mouse_pressed = false; }
    bool get_mouse_pressed() const { return mouse_pressed; }
};
