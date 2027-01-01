#pragma once

#include <raylib.h>

class game_window;
struct ship_durability;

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

    void update_layer(int index, float fraction, float dt, float hold_seconds);

public:
    explicit ship_status(game_window& window);

    void update(float dt, const ship_durability& current, const ship_durability& maximum,
                float capacitor, float capacitor_max);
    void draw() const;
    Rectangle bounds() const;
    bool contains(int x, int y) const;
};
