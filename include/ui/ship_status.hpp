#pragma once

#include <raylib.h>

class game_window;
struct ship_durability;

// Unscaled geometry of the bottom-centre status dial. Bottom-centre HUD
// notices (warp spool, docking/action status) use these to sit above it.
constexpr int kShipStatusDialSize = 150;
constexpr int kShipStatusDialMargin = 24;

// Bottom-centre circular hull status: shield / armor / structure rings around
// a capacitor ring. The current capacitor value sits in the centre and hover
// reveals every layer's current / maximum readout.
class ship_status {
private:
    game_window& window_;

    float fraction_[4] { 0.0f, 0.0f, 0.0f, 0.0f };
    float ghost_[4] { 0.0f, 0.0f, 0.0f, 0.0f };
    float hold_[4] { 0.0f, 0.0f, 0.0f, 0.0f };
    int current_value_[4] { 0, 0, 0, 0 };
    int max_value_[4] { 0, 0, 0, 0 };
    bool initialized_ = false;

    struct dial_uniforms {
        int origin = -1;
        int size = -1;
        int radius = -1;
        int border_width = -1;
        int ring_width = -1;
        int background = -1;
        int border = -1;
        int track = -1;
        int ring_radius = -1;
        int fraction = -1;
        int ghost = -1;
        int colors = -1;
    };
    Shader shader_ {};
    bool shader_loaded_ = false;
    dial_uniforms locs_;

    void update_layer(int index, float fraction, float dt, float hold_seconds);

public:
    explicit ship_status(game_window& window);

    void update(float dt, const ship_durability& current, const ship_durability& maximum,
                float capacitor, float capacitor_max);
    void draw() const;
    Rectangle bounds() const;
    bool contains(int x, int y) const;
};
