#include "ui/hangar_window.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <string>

#include "combat/weapon_def.hpp"
#include "ship/player_fleet.hpp"
#include "ship/ship_class.hpp"
#include "ui/ship_glyph.hpp"
#include "ui/ui_metrics.hpp"

namespace {

constexpr float kPanelWidth = 560.0f;
constexpr float kPanelHeight = 520.0f;
constexpr float kMargin = 24.0f;
constexpr float kPanelGap = 16.0f;
constexpr float kPadding = 14.0f;
constexpr float kRowHeight = 24.0f;
constexpr float kButtonHeight = 40.0f;
constexpr float kHeaderHeight = 58.0f;

const Color kBackground { 10, 14, 20, 230 };
const Color kHeaderFill { 0, 221, 255, 28 };
const Color kBorder { 0, 221, 255, 110 };
const Color kDivider { 0, 221, 255, 70 };
const Color kAccent { 0, 221, 255, 255 };
const Color kAccentMuted { 0, 221, 255, 200 };
const Color kText { 200, 212, 226, 255 };
const Color kTextBright { 236, 245, 255, 255 };
const Color kMuted { 128, 140, 154, 255 };
const Color kRowHover { 20, 30, 42, 180 };
const Color kRowActive { 0, 221, 255, 26 };
const Color kButton { 12, 18, 26, 230 };
const Color kButtonHover { 0, 221, 255, 45 };
const Color kShadow { 0, 0, 0, 110 };

std::string uppercase(const char* text) {
    std::string out;
    if (!text) {
        return out;
    }
    for (const char* p = text; *p; ++p) {
        out += static_cast<char>(toupper(static_cast<unsigned char>(*p)));
    }
    return out;
}

const char* ship_size_label(ship_size size) {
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

const char* weapon_size_label(weapon_size size) {
    switch (size) {
    case weapon_size::small: return "SMALL";
    case weapon_size::medium: return "MEDIUM";
    case weapon_size::large: return "LARGE";
    case weapon_size::capital: return "CAPITAL";
    }
    return "SMALL";
}

}

void hangar_window::open(const Rectangle& avoid) {
    visible_ = true;
    fitting_ = false;
    pressed_row_ = -1;
    pressed_button_ = false;
    rect_ = compute_layout(avoid).panel;
}

void hangar_window::close() {
    visible_ = false;
    fitting_ = false;
    pressed_row_ = -1;
    pressed_button_ = false;
    rect_ = {};
}

bool hangar_window::captures_pointer() const {
    if (!visible_) {
        return false;
    }
    return CheckCollisionPointRec(GetMousePosition(), rect_);
}

bool hangar_window::on_escape() {
    if (!visible_) {
        return false;
    }
    close();
    return true;
}

hangar_window::layout hangar_window::compute_layout(const Rectangle& avoid) const {
    const float s = ui_metrics_current().hud_scale;
    const float margin = float(ui_scaled(int(kMargin), s));
    const float gap = float(ui_scaled(int(kPanelGap), s));
    const float screen_width = float(GetScreenWidth());
    const float screen_height = float(GetScreenHeight());

    const float desired_width = float(ui_scaled(int(kPanelWidth), s));
    const float available = avoid.x - gap - margin;
    const float width = std::max(std::min(desired_width, available), 120.0f);
    const float height = std::max(std::min(
        float(ui_scaled(int(kPanelHeight), s)), screen_height - 2.0f * margin),
        float(ui_scaled(160, s)));

    layout l;
    l.panel = { margin, (screen_height - height) * 0.5f, width, height };
    l.header_height = ui_scaled(int(kHeaderHeight), s);
    l.row_height = ui_scaled(int(kRowHeight), s, 12);

    const int padding = ui_scaled(int(kPadding), s);
    const int button_height = ui_scaled(int(kButtonHeight), s);
    l.button = {
        l.panel.x + padding,
        l.panel.y + l.panel.height - padding - button_height,
        l.panel.width - 2.0f * padding,
        float(button_height)
    };
    l.rows_top = int(l.panel.y) + l.header_height + ui_scaled(8, s);
    const int rows_bottom = int(l.button.y) - ui_scaled(10, s);
    l.rows_visible = std::max(
        (rows_bottom - l.rows_top) / l.row_height, 0);
    return l;
}

int hangar_window::row_at(const layout& l, Vector2 mouse, int row_count) const {
    if (mouse.x < l.panel.x || mouse.x > l.panel.x + l.panel.width) {
        return -1;
    }
    if (mouse.y < float(l.rows_top)) {
        return -1;
    }
    const int index = int(mouse.y - float(l.rows_top)) / l.row_height;
    if (index < 0 || index >= row_count || index >= l.rows_visible) {
        return -1;
    }
    return index;
}

hangar_window_result hangar_window::update(const player_fleet& fleet,
                                         const Rectangle& avoid) {
    hangar_window_result result;
    if (!visible_) {
        return result;
    }

    const layout l = compute_layout(avoid);
    rect_ = l.panel;
    const Vector2 mouse = GetMousePosition();
    const int row_count = fitting_ ? 0 : fleet.size();

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        pressed_row_ = row_at(l, mouse, row_count);
        pressed_button_ = CheckCollisionPointRec(mouse, l.button);
    }

    if (!IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
        return result;
    }

    const int pressed_row = pressed_row_;
    const bool pressed_button = pressed_button_;
    pressed_row_ = -1;
    pressed_button_ = false;

    if (pressed_button && CheckCollisionPointRec(mouse, l.button)) {
        if (fitting_) {
            fitting_ = false;
        } else {
            close();
        }
        return result;
    }

    if (pressed_row >= 0 && row_at(l, mouse, row_count) == pressed_row) {
        if (pressed_row == fleet.active_index()) {
            fitting_ = true;
            selected_ = pressed_row;
            return result;
        }
        selected_ = pressed_row;
        fitting_ = true;
        result.action = hangar_window_action::select_ship;
        result.ship_index = pressed_row;
    }
    return result;
}

void hangar_window::draw(const player_fleet& fleet,
                         const Rectangle& avoid) const {
    if (!visible_) {
        return;
    }

    const float s = ui_metrics_current().hud_scale;
    const layout l = compute_layout(avoid);
    const int padding = ui_scaled(int(kPadding), s);
    const int title_font = ui_scaled(18, s, 12);
    const int subtitle_font = ui_scaled(10, s, 8);
    const int row_font = ui_scaled(12, s, 9);
    const int small_font = ui_scaled(10, s, 8);

    const int x = int(l.panel.x);
    const int y = int(l.panel.y);
    const int width = int(l.panel.width);
    const int height = int(l.panel.height);

    DrawRectangle(x + 3, y + 3, width, height, kShadow);
    DrawRectangleRec(l.panel, kBackground);
    DrawRectangle(x, y, width, l.header_height, kHeaderFill);
    DrawRectangleLinesEx(l.panel, 1.0f, kBorder);
    DrawRectangle(x, y + l.header_height - 1, width, 1, kDivider);

    const int selected = std::clamp(selected_, 0, std::max(fleet.size() - 1, 0));
    const player_ship_state& state = fleet.at(selected);
    const ship_class_def* cls = find_ship_class(state.class_id.c_str());

    const char* title = fitting_ ? "FITTING" : "SHIP HANGAR";
    DrawText(title, x + padding, y + ui_scaled(10, s), title_font, kTextBright);
    std::string subtitle;
    if (fitting_) {
        subtitle = cls ? uppercase(cls->name) : uppercase(state.class_id.c_str());
        if (cls) {
            subtitle += "  ";
            subtitle += ship_size_label(cls->size);
        }
    } else {
        subtitle = "SELECT A SHIP TO VIEW ITS FITTING";
    }
    DrawText(subtitle.c_str(), x + padding, y + ui_scaled(34, s),
             subtitle_font, kAccentMuted);

    const Vector2 mouse = GetMousePosition();
    if (!fitting_) {
        const int rows = std::min(fleet.size(), l.rows_visible);
        for (int i = 0; i < rows; i++) {
            const int row_y = l.rows_top + i * l.row_height;
            const bool active = i == fleet.active_index();
            const bool hovered = mouse.x >= l.panel.x
                && mouse.x <= l.panel.x + l.panel.width
                && mouse.y >= float(row_y)
                && mouse.y < float(row_y + l.row_height);

            if (active) {
                DrawRectangle(x + 1, row_y, width - 2, l.row_height, kRowActive);
                DrawRectangle(x + 1, row_y, 2, l.row_height, kAccent);
            } else if (hovered) {
                DrawRectangle(x + 1, row_y, width - 2, l.row_height, kRowHover);
            }

            const player_ship_state& entry = fleet.at(i);
            const ship_class_def* entry_class =
                find_ship_class(entry.class_id.c_str());
            const std::string name = entry_class
                ? uppercase(entry_class->name)
                : uppercase(entry.class_id.c_str());
            const Color name_color = active ? WHITE : kText;
            if (entry_class) {
                draw_ship_glyph(
                    { float(x + padding + 6), float(row_y) + l.row_height * 0.5f },
                    entry_class->size, 0.85f,
                    active ? kAccent : kText);
            }
            DrawText(name.c_str(), x + padding + 24,
                     row_y + (l.row_height - row_font) / 2,
                     row_font, name_color);

            const char* size_text =
                entry_class ? ship_size_label(entry_class->size) : "";
            const int size_width = MeasureText(size_text, small_font);
            const int active_width = MeasureText("ACTIVE", small_font);
            const int status_width = active
                ? active_width + ui_scaled(10, s)
                : 0;
            if (active) {
                DrawText("ACTIVE", x + width - padding - status_width,
                         row_y + (l.row_height - small_font) / 2,
                         small_font, kAccent);
            }
            DrawText(size_text,
                     x + width - padding - status_width - size_width,
                     row_y + (l.row_height - small_font) / 2,
                     small_font, kMuted);
        }
    } else if (cls) {
        const int rows = std::min(
            static_cast<int>(cls->hardpoints.size()), l.rows_visible);
        for (int i = 0; i < rows; i++) {
            const int row_y = l.rows_top + i * l.row_height;
            if (i % 2 == 0) {
                DrawRectangle(x + 1, row_y, width - 2, l.row_height,
                              Color { 20, 30, 42, 90 });
            }

            char slot[16];
            snprintf(slot, sizeof(slot), "SLOT %02d", i + 1);
            DrawText(slot, x + padding, row_y + (l.row_height - small_font) / 2,
                     small_font, kAccentMuted);

            const char* size_text = weapon_size_label(cls->hardpoints[i].size);
            DrawText(size_text, x + padding + ui_scaled(72, s),
                     row_y + (l.row_height - small_font) / 2,
                     small_font, kMuted);

            const std::string weapon_id =
                i < static_cast<int>(state.weapons.size())
                    ? state.weapons[i]
                    : std::string();
            const weapon_def* weapon = weapon_id.empty()
                ? nullptr
                : find_weapon(weapon_id.c_str());
            const char* weapon_name = weapon ? weapon->name : "EMPTY";
            DrawText(weapon_name, x + padding + ui_scaled(150, s),
                     row_y + (l.row_height - row_font) / 2,
                     row_font, weapon ? kTextBright : kMuted);
        }
    }

    const bool hovered = CheckCollisionPointRec(mouse, l.button);
    DrawRectangleRec(l.button, hovered ? kButtonHover : kButton);
    DrawRectangleLinesEx(l.button, 1.0f, hovered ? kAccent : kBorder);
    const char* label = fitting_ ? "BACK" : "CLOSE";
    const int button_font = ui_scaled(14, s, 10);
    const int label_width = MeasureText(label, button_font);
    DrawText(label,
             int(l.button.x + (l.button.width - label_width) * 0.5f),
             int(l.button.y + (l.button.height - button_font) * 0.5f),
             button_font,
             hovered ? WHITE : kTextBright);
}
