#include "ui/weapon_rack.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <string>

#include "combat/weapon_mount.hpp"
#include "ship/ship.hpp"
#include "ship/ship_class.hpp"

namespace {

constexpr int kColumns = 4;
constexpr int kRows = 3;
constexpr int kCellCount = kColumns * kRows;
constexpr float kMaxTileSize = 44.0f;
constexpr float kMinTileSize = 16.0f;
constexpr float kMaxTileGap = 8.0f;
constexpr float kGridGap = 8.0f;
constexpr float kScreenMargin = 8.0f;
constexpr int kTooltipFont = 12;

const Color kOnline { 0x00, 0xdd, 0xff, 255 };
const Color kOffline { 110, 120, 132, 255 };
const Color kOverload { 255, 140, 60, 255 };
const Color kBurnout { 150, 60, 50, 255 };
const Color kText { 220, 230, 240, 255 };
const Color kBackground { 10, 14, 20, 215 };
const Color kBackgroundHover { 16, 22, 32, 235 };
const Color kTrack { 26, 32, 42, 230 };
const Color kHeatCold { 255, 210, 80, 255 };
const Color kHeatHot { 255, 80, 40, 255 };
const Color kDamage { 220, 70, 60, 230 };
const Color kEmptyBackground { 12, 16, 22, 140 };
const Color kEmptyBorder { 110, 120, 132, 50 };
const Color kEmptyMark { 110, 120, 132, 120 };

struct grid_metrics {
    float tile;
    float gap;
};

grid_metrics choose_metrics(const Rectangle& status, const Rectangle& avoid) {
    const float grid_left = status.x + status.width + kGridGap;
    const float screen_right = float(GetScreenWidth()) - kScreenMargin;

    for (float tile = kMaxTileSize; tile >= kMinTileSize; tile -= 1.0f) {
        const float gap = std::clamp(tile / 5.5f, 2.0f, kMaxTileGap);
        const float width = kColumns * tile + (kColumns - 1) * gap;
        const float height = kRows * tile + (kRows - 1) * gap;
        const Rectangle grid {
            grid_left,
            status.y + status.height - height,
            width,
            height
        };
        if (grid.x + grid.width <= screen_right
            && !CheckCollisionRecs(grid, avoid)) {
            return { tile, gap };
        }
    }
    return { kMinTileSize, 2.0f };
}

Rectangle cell_rect(const Rectangle& status, const grid_metrics& metrics, int cell) {
    const float grid_height = kRows * metrics.tile + (kRows - 1) * metrics.gap;
    return {
        status.x + status.width + kGridGap
            + (cell % kColumns) * (metrics.tile + metrics.gap),
        status.y + status.height - grid_height
            + (cell / kColumns) * (metrics.tile + metrics.gap),
        metrics.tile,
        metrics.tile
    };
}

bool in_grid(const Rectangle& status, const grid_metrics& metrics, Vector2 point) {
    for (int cell = 0; cell < kCellCount; cell++) {
        if (CheckCollisionPointRec(point, cell_rect(status, metrics, cell))) {
            return true;
        }
    }
    return false;
}

int slot_at(const ship& player, const Rectangle& status,
            const grid_metrics& metrics, Vector2 point) {
    for (int cell = 0; cell < kCellCount && cell < player.hardpoint_count(); cell++) {
        if (!player.mount_at(cell)) {
            continue;
        }
        if (CheckCollisionPointRec(point, cell_rect(status, metrics, cell))) {
            return cell;
        }
    }
    return -1;
}

std::string abbreviate(const char* name) {
    std::string initials;
    bool at_word = true;
    for (const char* p = name; *p; ++p) {
        if (*p == ' ') {
            at_word = true;
            continue;
        }
        if (at_word) {
            initials += static_cast<char>(toupper(static_cast<unsigned char>(*p)));
            at_word = false;
        }
    }
    if (initials.size() >= 2) {
        return initials.substr(0, 3);
    }

    std::string short_name;
    for (const char* p = name; *p && short_name.size() < 3; ++p) {
        if (*p != ' ') {
            short_name += static_cast<char>(toupper(static_cast<unsigned char>(*p)));
        }
    }
    return short_name;
}

Color state_color(const weapon_mount& mount) {
    if (mount.burned_out()) {
        return kBurnout;
    }
    if (!mount.online()) {
        return kOffline;
    }
    return mount.overloaded() ? kOverload : kOnline;
}

void draw_centered(const char* text, const Rectangle& rect, int font_size,
                   Color color, float offset_y) {
    const int width = MeasureText(text, font_size);
    DrawText(text,
             int(rect.x + (rect.width - width) * 0.5f),
             int(rect.y + (rect.height - font_size) * 0.5f + offset_y),
             font_size,
             color);
}

void draw_tooltip(const weapon_mount& mount, const Rectangle& tile, Color accent) {
    char state[64];
    const int heat_percent = int(mount.heat() * 100.0f + 0.5f);

    if (mount.burned_out()) {
        snprintf(state, sizeof(state), "BURNED OUT");
    } else if (!mount.online()) {
        if (mount.heat() > 0.40f) {
            snprintf(state, sizeof(state), "OFFLINE  COOLING %d%%", heat_percent);
        } else {
            snprintf(state, sizeof(state), "OFFLINE");
        }
    } else if (mount.overloaded()) {
        snprintf(state, sizeof(state), "ONLINE  OVERLOAD  HEAT %d%%", heat_percent);
    } else {
        snprintf(state, sizeof(state), "ONLINE  HEAT %d%%", heat_percent);
    }

    char text[160];
    snprintf(text, sizeof(text), "%s  %s", mount.def().name, state);

    const int width = MeasureText(text, kTooltipFont);
    const Rectangle tip {
        tile.x + (tile.width - (width + 16.0f)) * 0.5f,
        tile.y - 26.0f,
        float(width + 16),
        22.0f
    };

    DrawRectangleRec(tip, Color { 8, 12, 18, 235 });
    DrawRectangleLinesEx(tip, 1.0f, Fade(accent, 160.0f / 255.0f));
    DrawText(text, int(tip.x) + 8, int(tip.y) + 5, kTooltipFont, kText);
}

}

bool weapon_rack::contains(const Rectangle& status_bounds, const Rectangle& avoid,
                           int x, int y) const {
    return in_grid(status_bounds, choose_metrics(status_bounds, avoid),
                   Vector2 { float(x), float(y) });
}

void weapon_rack::set_layout(const Rectangle& status_bounds,
                             const Rectangle& avoid, const ship* player) {
    layout_status_ = status_bounds;
    layout_avoid_ = avoid;
    layout_player_ = player;
}

bool weapon_rack::captures_pointer() const {
    if (!layout_player_) {
        return false;
    }
    const Vector2 mouse = GetMousePosition();
    return contains(layout_status_, layout_avoid_, int(mouse.x), int(mouse.y));
}

void weapon_rack::update(ship& player, const Rectangle& status_bounds,
                         const Rectangle& avoid) {
    const Vector2 mouse = GetMousePosition();
    const grid_metrics metrics = choose_metrics(status_bounds, avoid);

    if (IsMouseButtonPressed(MOUSE_RIGHT_BUTTON)) {
        const int slot = slot_at(player, status_bounds, metrics, mouse);
        if (weapon_mount* mount = player.mount_at(slot)) {
            mount->toggle_overload();
        }
    }

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        pressed_slot_ = slot_at(player, status_bounds, metrics, mouse);
    }

    if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
        const int pressed = pressed_slot_;
        pressed_slot_ = -1;
        if (pressed >= 0 && slot_at(player, status_bounds, metrics, mouse) == pressed) {
            if (weapon_mount* mount = player.mount_at(pressed)) {
                mount->toggle_online();
            }
        }
    }
}

void weapon_rack::draw(const ship& player, const Rectangle& status_bounds,
                       const Rectangle& avoid) const {
    if (player.hardpoint_count() <= 0) {
        return;
    }

    const grid_metrics metrics = choose_metrics(status_bounds, avoid);
    const int label_font = int(std::clamp(metrics.tile * 0.30f, 8.0f, 13.0f));
    const int heat_strip = std::max(2, int(metrics.tile * 0.09f));
    const int damage_strip = std::max(1, int(metrics.tile * 0.05f));

    const Vector2 mouse = GetMousePosition();
    const weapon_mount* hovered = nullptr;
    Rectangle hovered_rect {};

    for (int cell = 0; cell < kCellCount; cell++) {
        const Rectangle rect = cell_rect(status_bounds, metrics, cell);
        const bool hover = CheckCollisionPointRec(mouse, rect);
        const weapon_mount* mount =
            cell < player.hardpoint_count() ? player.mount_at(cell) : nullptr;

        if (!mount) {
            DrawRectangleRec(rect, hover ? kBackgroundHover : kEmptyBackground);
            DrawRectangleLinesEx(rect, 1.0f, kEmptyBorder);
            DrawRectangle(int(rect.x + rect.width * 0.5f) - 6,
                          int(rect.y + rect.height * 0.5f), 12, 1, kEmptyMark);
            continue;
        }

        const Color accent = state_color(*mount);

        DrawRectangleRec(rect, hover ? kBackgroundHover : kBackground);
        DrawRectangleLinesEx(rect, 1.0f, Fade(accent, hover ? 1.0f : 0.7f));

        const int inner_x = int(rect.x) + 2;
        const int inner_width = int(rect.width) - 4;

        const float damaged = 1.0f - mount->integrity();
        if (damaged > 0.001f) {
            const int damage_width = int(inner_width * damaged);
            DrawRectangle(inner_x + inner_width - damage_width, int(rect.y) + 2,
                          damage_width, damage_strip, kDamage);
        }

        const int heat_y = int(rect.y + rect.height) - 2 - heat_strip;
        DrawRectangle(inner_x, heat_y, inner_width, heat_strip, kTrack);
        if (mount->heat() > 0.001f) {
            DrawRectangle(inner_x, heat_y,
                          int(inner_width * mount->heat()), heat_strip,
                          ColorLerp(kHeatCold, kHeatHot, mount->heat()));
        }

        if (mount->cycling() || mount->cycle_progress() < 0.999f) {
            const float top = 2.0f + float(damage_strip);
            const float bottom = 2.0f + float(heat_strip);
            const float radius = (metrics.tile - top - bottom) * 0.5f - 1.5f;
            const float thickness = std::clamp(metrics.tile * 0.055f, 1.0f, 2.0f);
            const Vector2 center {
                rect.x + rect.width * 0.5f,
                rect.y + top + radius
            };
            DrawRing(center, radius - thickness, radius, 0.0f, 360.0f, 32,
                     Fade(accent, 0.20f));
            DrawRing(center, radius - thickness, radius, -90.0f,
                     -90.0f + 360.0f * mount->cycle_progress(), 48, accent);
        }

        const std::string label = abbreviate(mount->def().name);
        draw_centered(label.c_str(), rect, label_font,
                      mount->burned_out() ? kBurnout
                                          : (mount->online() ? kText : kOffline),
                      -2.0f);

        if (hover) {
            hovered = mount;
            hovered_rect = rect;
        }
    }

    if (hovered) {
        draw_tooltip(*hovered, hovered_rect, state_color(*hovered));
    }
}
