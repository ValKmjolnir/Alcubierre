#pragma once

#include <raylib.h>

class game_window;
class targetable;

// Right-hand target card: name, distance, lock state and the durability or
// reserve bars for whichever target the player has selected.
class target_status {
private:
    game_window& window_;

    const targetable* target_ = nullptr;
    float distance_km_ = 0.0f;
    float progress_ = 0.0f;
    bool locked_ = false;
    bool targeting_us_ = false;
    float incoming_progress_ = 0.0f;
    bool incoming_locked_ = false;
    float salvage_progress_ = -1.0f;

    float fraction_[3] { 0.0f, 0.0f, 0.0f };
    float ghost_[3] { 0.0f, 0.0f, 0.0f };
    float hold_[3] { 0.0f, 0.0f, 0.0f };
    bool initialized_ = false;

    void update_bar(int index, float fraction, float dt);

public:
    explicit target_status(game_window& window);

    void update(float dt, const targetable* target, float distance_km,
                float progress, bool locked, bool targeting_us,
                float incoming_progress, bool incoming_locked,
                float salvage_progress = -1.0f);
    void draw() const;
    Rectangle bounds() const;
    bool contains(int x, int y) const;
};
