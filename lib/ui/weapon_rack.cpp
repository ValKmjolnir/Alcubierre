#include "ui/weapon_rack.hpp"

#include <raylib.h>
#include <raymath.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "combat/weapon_mount.hpp"
#include "ship/ship.hpp"
#include "ship/ship_class.hpp"
#include "ui/sdf_shape.hpp"
#include "ui/ui_metrics.hpp"
#include "ui/weapon_glyph.hpp"

namespace {

constexpr int kColumns = 5;
constexpr int kRows = 3;
constexpr int kCellCount = kColumns * kRows;
constexpr int kButtonDiameter = 34;
constexpr int kButtonMinDiameter = 12;
constexpr int kButtonGap = 8;
constexpr int kGridGap = 8;
constexpr int kScreenMargin = 8;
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
    float diameter;
    float gap;
};

float grid_left_for(const Rectangle& status) {
    const float s = ui_metrics_current().hud_scale;
    return status.x + status.width + float(ui_scaled(kGridGap, s, 4));
}

grid_metrics choose_metrics(const Rectangle& status, const Rectangle& avoid) {
    const float s = ui_metrics_current().hud_scale;
    const float grid_left = grid_left_for(status);
    const float screen_right = float(GetScreenWidth())
        - float(ui_scaled(kScreenMargin, s, 4));
    const float min_diameter = float(ui_scaled(kButtonMinDiameter, s, 8));
    float diameter = float(ui_scaled(kButtonDiameter, s, 10));
    float gap = float(ui_scaled(kButtonGap, s, 2));

    for (int guard = 0; guard < 32; guard++) {
        const float width =
            kColumns * diameter + (kColumns - 1) * gap;
        const float height =
            kRows * diameter + (kRows - 1) * gap;
        const Rectangle grid {
            grid_left,
            status.y + (status.height - height) * 0.5f,
            width,
            height
        };
        if (grid.x + grid.width <= screen_right
            && !CheckCollisionRecs(grid, avoid)) {
            return { diameter, gap };
        }
        if (diameter <= min_diameter && gap <= 1.0f) {
            break;
        }
        diameter = std::max(min_diameter, diameter * 0.92f);
        gap = std::max(1.0f, gap * 0.92f);
    }
    return { diameter, gap };
}

Rectangle cell_rect(const Rectangle& status, const grid_metrics& metrics,
                    int cell) {
    const float grid_width =
        kColumns * metrics.diameter + (kColumns - 1) * metrics.gap;
    const float grid_height =
        kRows * metrics.diameter + (kRows - 1) * metrics.gap;
    return {
        grid_left_for(status)
            + (cell % kColumns) * (metrics.diameter + metrics.gap),
        status.y + (status.height - grid_height) * 0.5f
            + (cell / kColumns) * (metrics.diameter + metrics.gap),
        metrics.diameter,
        metrics.diameter
    };
}

Vector2 cell_center(const Rectangle& rect) {
    return {
        rect.x + rect.width * 0.5f,
        rect.y + rect.height * 0.5f
    };
}

bool in_circle(const Rectangle& rect, Vector2 point) {
    return Vector2Distance(point, cell_center(rect)) <= rect.width * 0.5f;
}

bool in_grid(const Rectangle& status, const grid_metrics& metrics,
             Vector2 point) {
    for (int cell = 0; cell < kCellCount; cell++) {
        if (in_circle(cell_rect(status, metrics, cell), point)) {
            return true;
        }
    }
    return false;
}

int slot_at(const ship& player, const Rectangle& status,
            const grid_metrics& metrics, Vector2 point) {
    for (int cell = 0; cell < kCellCount && cell < player.hardpoint_count();
         cell++) {
        if (!player.mount_at(cell)) {
            continue;
        }
        if (in_circle(cell_rect(status, metrics, cell), point)) {
            return cell;
        }
    }
    return -1;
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

void draw_tooltip(const weapon_mount& mount, const Rectangle& tile,
                  Color accent) {
    char state[64];
    const int heat_percent = int(mount.heat() * 100.0f + 0.5f);

    if (mount.burned_out()) {
        snprintf(state, sizeof(state), "BURNED OUT");
    } else if (!mount.online()) {
        if (mount.heat() > 0.40f) {
            snprintf(state, sizeof(state), "OFFLINE  COOLING %d%%",
                     heat_percent);
        } else {
            snprintf(state, sizeof(state), "OFFLINE");
        }
    } else if (mount.overloaded()) {
        snprintf(state, sizeof(state), "ONLINE  OVERLOAD  HEAT %d%%",
                 heat_percent);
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

bool weapon_rack::contains(const Rectangle& status_bounds,
                           const Rectangle& avoid, int x, int y) const {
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
    return contains(layout_status_, layout_avoid_, int(mouse.x),
                    int(mouse.y));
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
        if (pressed >= 0
            && slot_at(player, status_bounds, metrics, mouse) == pressed) {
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
    const float radius = metrics.diameter * 0.5f;
    const float border = std::max(1.0f, radius * 0.10f);
    const float arc_radius = radius * 0.80f;
    const float arc_width = std::max(1.0f, radius * 0.12f);

    const Vector2 mouse = GetMousePosition();
    const weapon_mount* hovered = nullptr;
    Rectangle hovered_rect {};

    for (int cell = 0; cell < kCellCount; cell++) {
        const Rectangle rect = cell_rect(status_bounds, metrics, cell);
        const Vector2 center = cell_center(rect);
        const bool hover = in_circle(rect, mouse);
        const weapon_mount* mount =
            cell < player.hardpoint_count() ? player.mount_at(cell) : nullptr;

        if (!mount) {
            sdf_shape::draw_disc(center, std::max(radius - 1.0f, 1.0f),
                                 hover ? kBackgroundHover : kEmptyBackground);
            sdf_shape::draw_ring(
                center, std::max(radius - 1.5f, 0.5f),
                std::max(radius - 0.5f, 1.0f), 0.0f, 360.0f,
                kEmptyBorder);
            const float mark = radius * 0.22f;
            DrawLineEx({ center.x - mark, center.y },
                       { center.x + mark, center.y }, 1.0f, kEmptyMark);
            continue;
        }

        const Color accent = state_color(*mount);

        sdf_shape::draw_disc(center, std::max(radius - 1.0f, 1.0f),
                             hover ? kBackgroundHover : kBackground);
        sdf_shape::draw_ring(
            center, std::max(radius - border, 0.5f), radius,
            0.0f, 360.0f, Fade(accent, hover ? 1.0f : 0.7f));

        const float damaged = 1.0f - mount->integrity();
        if (damaged > 0.001f) {
            sdf_shape::draw_ring(
                center, arc_radius - arc_width * 0.5f,
                arc_radius + arc_width * 0.5f,
                215.0f, 215.0f + 110.0f * damaged, kDamage);
        }
        sdf_shape::draw_ring(
            center, arc_radius - arc_width * 0.5f,
            arc_radius + arc_width * 0.5f,
            35.0f, 145.0f, kTrack);
        if (mount->heat() > 0.001f) {
            sdf_shape::draw_ring(
                center, arc_radius - arc_width * 0.5f,
                arc_radius + arc_width * 0.5f,
                35.0f, 35.0f + 110.0f * mount->heat(),
                ColorLerp(kHeatCold, kHeatHot, mount->heat()));
        }

        if (mount->cycling() || mount->cycle_progress() < 0.999f) {
            sdf_shape::draw_ring(
                center, radius - border * 1.6f, radius,
                0.0f, 360.0f, Fade(accent, 0.18f));
            sdf_shape::draw_ring(
                center, radius - border * 1.6f, radius,
                -90.0f, -90.0f + 360.0f * mount->cycle_progress(),
                accent);
        }

        const Color icon_color = mount->burned_out()
            ? kBurnout
            : (mount->online() ? mount->def().color : kOffline);
        const float glyph_scale = std::max(3.2f, metrics.diameter * 0.22f);
        draw_weapon_glyph(center, glyph_scale, mount->def(), icon_color);

        if (hover) {
            hovered = mount;
            hovered_rect = rect;
        }
    }

    if (hovered) {
        draw_tooltip(*hovered, hovered_rect, state_color(*hovered));
    }
}
