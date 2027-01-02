#pragma once

#include <raylib.h>

#include <vector>

class game_window;
class ship;
class targetable;

// Top-right row of circular icons for the player's current outbound locks.
// Each icon shows a ship/asteroid glyph, lock progress or durability rings and
// distance; clicking a disc switches the current focus target. The focused
// disc is highlighted with an outer accent ring.
class target_locks {
public:
    explicit target_locks(game_window& window);

    void update(const ship* player, const targetable* focus,
                const Rectangle& avoid);
    void draw() const;

    Rectangle bounds() const { return bounds_; }
    bool contains(int x, int y) const;
    targetable* target_at(int x, int y) const;

private:
    struct entry {
        targetable* target = nullptr;
        float progress = 0.0f;
        bool locked = false;
        float distance_km = 0.0f;
        bool targeting_us = false;
        float incoming_progress = 0.0f;
        bool incoming_locked = false;
    };
    struct slot {
        Rectangle rect {};
        Vector2 center {};
        float radius = 0.0f;
    };

    game_window& window_;
    std::vector<entry> entries_;
    std::vector<slot> slots_;
    const targetable* focus_ = nullptr;
    Rectangle bounds_ {};
    float disc_radius_ = 0.0f;
    float halo_padding_ = 0.0f;
    int distance_font_ = 0;
    int distance_gap_ = 0;
};
