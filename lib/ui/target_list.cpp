#include "ui/target_list.hpp"
#include "ui/ui_metrics.hpp"

#include <raymath.h>

#include <algorithm>
#include <cstdio>

#include "ship/ship.hpp"
#include "ship/ship_class.hpp"
#include "ui/lock_badge.hpp"
#include "ui/location_tag.hpp"
#include "ui/relation_style.hpp"
#include "ui/ship_glyph.hpp"
#include "utils/game_config.hpp"
#include "utils/units.hpp"

namespace {

constexpr int kPanelWidth = 340;
constexpr int kPanelHeightMin = 96;
constexpr int kPanelHeightMax = 320;
constexpr int kPadding = 10;
constexpr int kTypeColumn = 110;
constexpr int kStatusColumn = 178;
constexpr int kHeaderOffset = ui_window::kTitleHeight + 6;
constexpr int kRowsTop = kHeaderOffset + 16;
constexpr int kRowHeight = 18;

int visible_rows(int panel_height) {
    const int usable = panel_height - kRowsTop - 6;
    return usable > 0 ? usable / kRowHeight : 0;
}

constexpr float kToggleSize = 64.0f;
constexpr float kToggleGap = 8.0f;

const Color kText { 200, 210, 220, 255 };
const Color kMuted { 130, 140, 152, 255 };
const Color kAccent { 0x00, 0xdd, 0xff, 255 };
const Color kRowHover { 20, 30, 42, 180 };
const Color kRowSelected { 0x00, 0xdd, 0xff, 26 };

const char* size_label(ship_size size) {
    switch (size) {
    case ship_size::frigate: return "FRIGATE";
    case ship_size::destroyer: return "DESTROYER";
    case ship_size::cruiser: return "CRUISER";
    case ship_size::battlecruiser: return "BATTLECRUISER";
    case ship_size::battleship: return "BATTLESHIP";
    case ship_size::carrier: return "CARRIER";
    case ship_size::dreadnought: return "DREADNOUGHT";
    case ship_size::supercarrier: return "SUPERCARRIER";
    case ship_size::titan: return "TITAN";
    }
    return "TITAN";
}

void format_distance(char* out, size_t size, float km) {
    if (km < 10.0f) {
        snprintf(out, size, "%.2f km", km);
    } else {
        snprintf(out, size, "%.1f km", km);
    }
}

}

target_list::target_list()
    : panel(location_tag::left(), location_tag::bottom() + 11,
            kPanelWidth, kPanelHeightMin, Color { 8, 12, 18, 215 }) {
    panel.set_title("TARGETS");
    panel.set_draggable(true);
    panel.set_border(Color { 0x00, 0xdd, 0xff, 150 });
}

void target_list::set_visible(bool flag) {
    panel.set_visible(flag);
    if (!flag) {
        pressed_ship_ = nullptr;
    }
}

Rectangle target_list::toggle_rect(const Rectangle& status_bounds) const {
    const ui_metrics& m = ui_metrics_current();
    const float size = float(ui_scaled(int(kToggleSize), m.hud_scale));
    const float gap = float(ui_scaled(int(kToggleGap), m.hud_scale));
    return {
        status_bounds.x - gap - size - gap - size,
        status_bounds.y,
        size,
        size
    };
}

bool target_list::contains_toggle(const Rectangle& status_bounds, int x, int y) const {
    return CheckCollisionPointRec(
        Vector2 { float(x), float(y) }, toggle_rect(status_bounds));
}

void target_list::draw_toggle(const Rectangle& status_bounds) const {
    const ui_metrics& m = ui_metrics_current();
    const int title_font = ui_scaled(11, m.hud_scale, 9);
    const int state_font = ui_scaled(14, m.hud_scale, 10);
    const Rectangle rect = toggle_rect(status_bounds);
    const bool enabled = game_config::singleton().get_enable_target_list();
    const bool hovered = CheckCollisionPointRec(GetMousePosition(), rect);
    const Color accent = enabled ? kAccent : Color { 110, 120, 132, 255 };

    DrawRectangleRec(rect, hovered ? Color { 16, 22, 32, 230 } : Color { 10, 14, 20, 205 });
    DrawRectangleLinesEx(rect, 1.0f,
                         enabled ? Color { 0x00, 0xdd, 0xff, 180 } : Color { 0x00, 0xdd, 0xff, 60 });

    const char* title = "TARGETS";
    const char* state = enabled ? "ON" : "OFF";

    const int title_width = MeasureText(title, title_font);
    DrawText(title,
             int(rect.x + (rect.width - title_width) * 0.5f),
             int(rect.y + rect.height * 0.20f),
             title_font,
             accent);

    const int state_width = MeasureText(state, state_font);
    DrawText(state,
             int(rect.x + (rect.width - state_width) * 0.5f),
             int(rect.y + rect.height * 0.53f),
             state_font,
             accent);
}

int target_list::row_at(int x, int y) const {
    const int left = panel.x() + 1;
    const int right = panel.x() + panel.width() - 1;
    if (x < left || x > right) {
        return -1;
    }

    const int top = panel.y() + kRowsTop;
    if (y < top) {
        return -1;
    }

    const int index = (y - top) / kRowHeight;
    if (index < 0 || index >= static_cast<int>(rows_.size())
        || index >= visible_rows(panel.height())) {
        return -1;
    }
    return index;
}

ship* target_list::update(const std::vector<ship*>& lockables, const ship* target,
                          const Vector3& player_position, const ship* player) {
    (void)target;

    if (!panel.get_visible()) {
        pressed_ship_ = nullptr;
        return nullptr;
    }

    rows_.clear();
    for (ship* candidate : lockables) {
        if (!candidate || candidate->destroyed()) {
            continue;
        }
        const bool locking = player != nullptr && player->is_locking(candidate);
        const bool locked = player != nullptr && player->is_locked(candidate);
        rows_.push_back(row {
            candidate,
            units_to_km(Vector3Distance(player_position, candidate->aim_point())),
            locking,
            locked,
            player ? player->lock_progress(candidate) : 0.0f
        });
    }
    std::sort(rows_.begin(), rows_.end(),
              [](const row& a, const row& b) { return a.km < b.km; });

    int desired_height = kRowsTop + static_cast<int>(rows_.size()) * kRowHeight + 8;
    desired_height = std::min(std::max(desired_height, kPanelHeightMin),
                              kPanelHeightMax);
    if (desired_height != panel.height()) {
        panel.set_size(kPanelWidth, desired_height);
    }

    panel.clamp_inside_screen();
    panel.update_input();

    const Vector2 mouse = GetMousePosition();
    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        const int pressed = row_at(int(mouse.x), int(mouse.y));
        pressed_ship_ = pressed >= 0 ? rows_[pressed].target : nullptr;
    }
    if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
        ship* pressed = pressed_ship_;
        pressed_ship_ = nullptr;

        const int released = row_at(int(mouse.x), int(mouse.y));
        if (pressed && released >= 0 && rows_[released].target == pressed
            && pressed->relation() == ship_relation::hostile) {
            return pressed;
        }
    }

    return nullptr;
}

void target_list::draw(const ship* target) {
    if (!panel.get_visible()) {
        return;
    }

    panel.draw();

    const int x = panel.x();
    const int y = panel.y();
    const int right = x + kPanelWidth - kPadding;
    const Vector2 mouse = GetMousePosition();

    BeginScissorMode(x + 1, y + kHeaderOffset - 2,
                     kPanelWidth - 2, panel.height() - kHeaderOffset + 1);

    DrawText("SHIP", x + kPadding + 8, y + kHeaderOffset, 10, kMuted);
    DrawText("TYPE", x + kTypeColumn, y + kHeaderOffset, 10, kMuted);
    DrawText("LOCK", x + kStatusColumn, y + kHeaderOffset, 10, kMuted);
    DrawText("DIST", right - MeasureText("DIST", 10), y + kHeaderOffset, 10, kMuted);

    if (rows_.empty()) {
        DrawText("NO TARGETS", x + kPadding, y + kRowsTop + 4, 12, kMuted);
        EndScissorMode();
        return;
    }

    const int rows_fit = visible_rows(panel.height());
    for (size_t i = 0; i < rows_.size() && static_cast<int>(i) < rows_fit; i++) {
        const int row_y = y + kRowsTop + static_cast<int>(i) * kRowHeight;
        const bool selected = rows_[i].target == target;
        const bool hovered = mouse.x >= float(x + 1) && mouse.x <= float(x + kPanelWidth - 2)
            && mouse.y >= float(row_y) && mouse.y < float(row_y + kRowHeight);

        if (selected) {
            DrawRectangle(x + 1, row_y, kPanelWidth - 2, kRowHeight, kRowSelected);
            DrawRectangle(x + 1, row_y, 2, kRowHeight, kAccent);
        } else if (hovered) {
            DrawRectangle(x + 1, row_y, kPanelWidth - 2, kRowHeight, kRowHover);
        }

        const ship_class_def& cls = rows_[i].target->ship_class();
        const Color name_color = selected
            ? WHITE
            : relation_color(rows_[i].target->relation());
        draw_ship_glyph(
            { float(x + kPadding + 7), float(row_y) + kRowHeight * 0.5f - 1.0f },
            cls.size, 0.85f, name_color);
        DrawText(cls.name,
                 x + kPadding + 18 + (selected ? 2 : 0), row_y + 3, 12,
                 name_color);
        DrawText(size_label(cls.size), x + kTypeColumn, row_y + 4, 10, kMuted);

        if (rows_[i].locking || rows_[i].locked) {
            lock_badge::draw(
                { float(x + kStatusColumn + 6),
                  float(row_y) + kRowHeight * 0.5f - 1.0f },
                5.5f, rows_[i].progress, rows_[i].locked, kAccent);
        }

        char distance[32];
        format_distance(distance, sizeof(distance), rows_[i].km);
        DrawText(distance,
                 right - MeasureText(distance, 12), row_y + 3, 12,
                 selected ? kAccent : kMuted);
    }

    EndScissorMode();
}
