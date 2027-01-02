#pragma once

#include <raylib.h>

class game_window;

enum class start_action {
    none,
    continue_game,
    play,
    settings,
    quit
};

// Title screen drawn over an empty starfield: big game title and stacked
// buttons. Clicks only count when press and release land on the same button,
// matching the rest of the UI. CONTINUE resumes the last save slot when one is
// remembered; PLAY opens the save-slot picker.
class start_screen {
private:
    game_window& window_;
    int pressed_button_ = -1;
    bool continue_available_ = false;

    Rectangle button_rect(int index) const;
    int hit_button(const Vector2& point) const;
    int button_count() const;
    const char* button_label(int index) const;
    start_action action_for(int index) const;

public:
    explicit start_screen(game_window& window);

    void set_continue_available(bool available) {
        continue_available_ = available;
    }
    start_action update();
    void draw(bool settings_open = false) const;
    int content_top() const;
    void cancel_input() { pressed_button_ = -1; }
};
