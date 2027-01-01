#include "ui/clone_window.hpp"

#include <algorithm>
#include <cstdio>
#include <string>

#include "scenes/grid_def.hpp"
#include "ship/station_storage.hpp"
#include "ui/close_button.hpp"
#include "ui/ui_metrics.hpp"

namespace {

constexpr float kPanelWidth = 640.0f;
constexpr float kPanelHeight = 540.0f;
constexpr float kMargin = 24.0f;
constexpr float kPanelGap = 16.0f;
constexpr float kPadding = 14.0f;
constexpr float kHeaderHeight = 58.0f;
constexpr float kRowHeight = 44.0f;
constexpr float kActionHeight = 36.0f;
constexpr float kSummaryHeight = 18.0f;

const Color kBackground { 10, 14, 20, 236 };
const Color kHeaderFill { 0, 221, 255, 28 };
const Color kBorder { 0, 221, 255, 110 };
const Color kDivider { 0, 221, 255, 70 };
const Color kAccent { 0, 221, 255, 255 };
const Color kAccentMuted { 0, 221, 255, 200 };
const Color kText { 200, 212, 226, 255 };
const Color kTextBright { 236, 245, 255, 255 };
const Color kMuted { 128, 140, 154, 255 };
const Color kReady { 120, 255, 180, 255 };
const Color kLocked { 255, 190, 90, 255 };
const Color kRowHover { 20, 30, 42, 180 };
const Color kRowActive { 0, 221, 255, 26 };
const Color kRowStripe { 20, 30, 42, 90 };
const Color kButton { 12, 18, 26, 230 };
const Color kButtonHover { 0, 221, 255, 45 };
const Color kButtonDisabled { 8, 12, 18, 160 };
const Color kTrack { 26, 32, 42, 210 };
const Color kThumb { 0, 221, 255, 140 };
const Color kShadow { 0, 0, 0, 110 };

void draw_button(const Rectangle& rect, const char* label, bool enabled,
                 bool hovered, int font_size) {
    if (enabled && hovered) {
        DrawRectangleRec(rect, kButtonHover);
    } else {
        DrawRectangleRec(rect, enabled ? kButton : kButtonDisabled);
    }
    DrawRectangleLinesEx(rect, 1.0f,
                         enabled && hovered ? kAccent : kBorder);
    const int width = MeasureText(label, font_size);
    DrawText(label,
             int(rect.x + (rect.width - width) * 0.5f),
             int(rect.y + (rect.height - font_size) * 0.5f),
             font_size,
             enabled ? (hovered ? WHITE : kTextBright) : kMuted);
}

void draw_right(const char* text, int right_x, int y, int font_size,
                Color color) {
    DrawText(text, right_x - MeasureText(text, font_size), y, font_size,
             color);
}

std::string station_display_name(scene_id station) {
    const grid_def& def = grid_def_for(station);
    return std::string(def.system) + " " + def.site;
}

// INSTALL / REMOVE share the row with SET HOME STATION unless the current
// station already is the clone's home station.
int action_rects(const Rectangle& panel, int padding, int gap,
                 const Rectangle& template_rect, bool show_home,
                 Rectangle out[3]) {
    const int count = show_home ? 3 : 2;
    const float width = (panel.width - 2.0f * float(padding)
                         - float(gap) * float(count - 1)) / float(count);
    for (int i = 0; i < count; i++) {
        out[i] = {
            panel.x + float(padding) + float(i) * (width + float(gap)),
            template_rect.y,
            width,
            template_rect.height,
        };
    }
    return count;
}

}

void clone_window::open(const Rectangle& avoid) {
    visible_ = true;
    selected_ = 0;
    scroll_ = 0;
    dragging_ = false;
    pressed_kind_ = press_kind::none;
    pressed_index_ = -1;
    rect_ = compute_layout(avoid).panel;
}

void clone_window::close() {
    visible_ = false;
    dragging_ = false;
    pressed_kind_ = press_kind::none;
    pressed_index_ = -1;
    rect_ = {};
}

bool clone_window::captures_pointer() const {
    if (!visible_) {
        return false;
    }
    return CheckCollisionPointRec(GetMousePosition(), rect_);
}

clone_window::layout clone_window::compute_layout(
    const Rectangle& avoid) const {
    const float s = ui_metrics_current().hud_scale;
    const float margin = float(ui_scaled(int(kMargin), s));
    const float gap = float(ui_scaled(int(kPanelGap), s));
    const float screen_height = float(GetScreenHeight());
    const float desired_width = float(ui_scaled(int(kPanelWidth), s));
    const float left = float(ui_window_left_limit()) + margin;
    const float available = avoid.x - gap - left;
    const float width = std::max(std::min(desired_width, available), 120.0f);
    const float height = std::max(std::min(
        float(ui_scaled(int(kPanelHeight), s)),
        screen_height - 2.0f * margin),
        float(ui_scaled(160, s)));
    return layout_for({
        left, (screen_height - height) * 0.5f, width, height
    });
}

clone_window::layout clone_window::layout_for(
    const Rectangle& panel) const {
    const float s = ui_metrics_current().hud_scale;
    layout l;
    l.panel = panel;
    l.padding = ui_scaled(int(kPadding), s);
    l.header_height = ui_scaled(int(kHeaderHeight), s);
    l.close = close_button_rect(panel);

    const int action_height = ui_scaled(int(kActionHeight), s, 22);
    const int action_top = int(panel.y + panel.height) - l.padding
        - action_height;
    const int action_gap = ui_scaled(6, s, 3);
    const float action_width = (panel.width - 2.0f * float(l.padding)
                                - float(action_gap) * 2.0f) / 3.0f;
    for (int i = 0; i < 3; i++) {
        l.actions[i] = {
            panel.x + float(l.padding)
                + float(i) * (action_width + float(action_gap)),
            float(action_top),
            action_width,
            float(action_height)
        };
    }

    const int summary_height = ui_scaled(int(kSummaryHeight), s, 12);
    l.summary_y = action_top - ui_scaled(6, s, 3) - summary_height;
    l.rows_top = int(panel.y) + l.header_height + l.padding;
    l.rows_bottom = l.summary_y - ui_scaled(6, s, 3);
    l.row_height = ui_scaled(int(kRowHeight), s, 30);
    l.rows_visible = std::max(
        (l.rows_bottom - l.rows_top) / l.row_height, 1);
    return l;
}

int clone_window::row_at(const layout& l, Vector2 mouse,
                         int row_count) const {
    if (mouse.x < l.panel.x + 1.0f
        || mouse.x > l.panel.x + l.panel.width - 1.0f) {
        return -1;
    }
    if (mouse.y < float(l.rows_top) || mouse.y >= float(l.rows_bottom)) {
        return -1;
    }
    const int visible = int(mouse.y - float(l.rows_top)) / l.row_height;
    if (visible < 0 || visible >= l.rows_visible) {
        return -1;
    }
    const int index = scroll_ + visible;
    return index < row_count ? index : -1;
}

clone_window_result clone_window::update(const clone_state& clone,
                                         const station_storage& storage,
                                         scene_id station, int aurels,
                                         const Rectangle& avoid) {
    clone_window_result result;
    if (!visible_) {
        return result;
    }
    const layout initial = compute_layout(avoid);
    const int screen_width = GetScreenWidth();
    const int screen_height = GetScreenHeight();
    if (int(rect_.width) != int(initial.panel.width)
        || int(rect_.height) != int(initial.panel.height)) {
        rect_ = initial.panel;
        dragging_ = false;
    }
    const float min_x = float(ui_window_left_limit());
    const float max_x = std::max(
        float(screen_width - int(rect_.width)), min_x);
    rect_.x = std::clamp(rect_.x, min_x, max_x);
    rect_.y = std::clamp(
        rect_.y, 0.0f,
        float(std::max(screen_height - int(rect_.height), 0)));
    layout l = layout_for(rect_);
    const float s = ui_metrics_current().hud_scale;
    const bool at_home = clone.home_station == station;
    Rectangle actions[3] {};
    const int action_count = action_rects(
        l.panel, l.padding, ui_scaled(6, s, 3), l.actions[0], !at_home,
        actions);
    const Vector2 mouse = GetMousePosition();
    const int row_count = implant_definition_count();
    if (row_count > 0) {
        selected_ = std::clamp(selected_, 0, row_count - 1);
    }
    const int max_scroll = std::max(row_count - l.rows_visible, 0);

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        pressed_kind_ = press_kind::none;
        pressed_index_ = -1;
        if (CheckCollisionPointRec(mouse, l.close)) {
            pressed_kind_ = press_kind::close;
        } else if (CheckCollisionPointRec(mouse, {
                l.panel.x, l.panel.y, l.panel.width,
                float(l.header_height) })) {
            dragging_ = true;
            drag_offset_ = { mouse.x - rect_.x, mouse.y - rect_.y };
        } else {
            bool action_pressed = false;
            for (int i = 0; i < action_count; i++) {
                if (CheckCollisionPointRec(mouse, actions[i])) {
                    pressed_kind_ = press_kind::action;
                    pressed_index_ = i;
                    action_pressed = true;
                    break;
                }
            }
            if (!action_pressed) {
                const int row = row_at(l, mouse, row_count);
                if (row >= 0) {
                    pressed_kind_ = press_kind::row;
                    pressed_index_ = row;
                }
            }
        }
    }

    if (dragging_) {
        if (!IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
            dragging_ = false;
            pressed_kind_ = press_kind::none;
            pressed_index_ = -1;
            return result;
        }
        rect_.x = std::clamp(
            mouse.x - drag_offset_.x, min_x,
            max_x);
        rect_.y = std::clamp(
            mouse.y - drag_offset_.y, 0.0f,
            float(std::max(screen_height - int(rect_.height), 0)));
        l = layout_for(rect_);
    }

    if (CheckCollisionPointRec(mouse, l.panel)) {
        const float wheel = GetMouseWheelMove();
        if (wheel > 0.0f) {
            scroll_--;
        } else if (wheel < 0.0f) {
            scroll_++;
        }
    }
    scroll_ = std::clamp(scroll_, 0, max_scroll);

    if (!IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
        return result;
    }
    const press_kind kind = pressed_kind_;
    const int index = pressed_index_;
    pressed_kind_ = press_kind::none;
    pressed_index_ = -1;

    if (kind == press_kind::close && CheckCollisionPointRec(mouse, l.close)) {
        close();
        return result;
    }
    if (kind == press_kind::row
        && row_at(l, mouse, row_count) == index) {
        selected_ = index;
        return result;
    }
    if (kind != press_kind::action || index < 0 || index >= action_count
        || !CheckCollisionPointRec(mouse, actions[index])) {
        return result;
    }

    const int logical = at_home ? index + 1 : index;
    if (logical == 0) {
        if (clone_can_update_home(clone, aurels, station)) {
            result.action = clone_window_action::update_home;
        }
        return result;
    }
    if (row_count <= 0) {
        return result;
    }
    const implant_def* def =
        &implant_definitions()[std::clamp(selected_, 0, row_count - 1)];
    if (logical == 1) {
        if (clone_can_install(clone, storage, station, def->id)) {
            result.action = clone_window_action::install;
            result.implant_id = def->id;
        }
        return result;
    }
    const char* installed = clone_implant_in_slot(clone, def->slot);
    if (installed && TextIsEqual(installed, def->id)) {
        result.action = clone_window_action::remove;
        result.slot = def->slot;
    }
    return result;
}

void clone_window::draw(const clone_state& clone,
                        const station_storage& storage,
                        scene_id station, int aurels) const {
    if (!visible_) {
        return;
    }
    const float s = ui_metrics_current().hud_scale;
    const layout l = layout_for(rect_);
    const Vector2 mouse = GetMousePosition();
    const int title_font = ui_scaled(18, s, 12);
    const int subtitle_font = ui_scaled(10, s, 8);
    const int row_title_font = ui_scaled(13, s, 10);
    const int small_font = ui_scaled(10, s, 8);
    const int button_font = ui_scaled(12, s, 9);
    const int x = int(l.panel.x);
    const int y = int(l.panel.y);
    const int width = int(l.panel.width);
    const int height = int(l.panel.height);

    DrawRectangle(x + 3, y + 3, width, height, kShadow);
    DrawRectangleRec(l.panel, kBackground);
    DrawRectangle(x, y, width, l.header_height, kHeaderFill);
    DrawRectangleLinesEx(l.panel, 1.0f, kBorder);
    DrawRectangle(x, y + l.header_height - 1, width, 1, kDivider);

    DrawText("CLONE BAY", x + l.padding, y + ui_scaled(8, s),
             title_font, kTextBright);
    char subtitle[160];
    snprintf(subtitle, sizeof(subtitle),
             "CLONE STATION: %s   AURELS %d   RELOCATION COST %d",
             station_display_name(clone.home_station).c_str(),
             aurels, kCloneUpdateCost);
    DrawText(subtitle, x + l.padding, y + ui_scaled(34, s),
             subtitle_font, kAccentMuted);
    draw_close_button(l.close, CheckCollisionPointRec(mouse, l.close));

    const int row_count = implant_definition_count();
    const int right_x = int(l.panel.x + l.panel.width) - l.padding - 2;
    for (int visible = 0; visible < l.rows_visible; visible++) {
        const int index = scroll_ + visible;
        if (index >= row_count) {
            break;
        }
        const int row_y = l.rows_top + visible * l.row_height;
        const bool selected = index == selected_;
        const bool hovered = row_at(l, mouse, row_count) == index;
        if (selected) {
            DrawRectangle(x + 1, row_y, width - 2, l.row_height, kRowActive);
            DrawRectangle(x + 1, row_y, 2, l.row_height, kAccent);
        } else if (hovered) {
            DrawRectangle(x + 1, row_y, width - 2, l.row_height, kRowHover);
        } else if ((index % 2) == 1) {
            DrawRectangle(x + 1, row_y, width - 2, l.row_height, kRowStripe);
        }

        const implant_def& def = implant_definitions()[index];
        const int owned = storage.cargo_count(station, def.id);
        const char* installed = clone_implant_in_slot(clone, def.slot);
        const bool is_installed =
            installed != nullptr && TextIsEqual(installed, def.id);
        const bool slot_busy = installed != nullptr && !is_installed;

        const int line1_y = row_y + ui_scaled(4, s, 2);
        const int line2_y = row_y + l.row_height - small_font
            - ui_scaled(4, s, 2);
        DrawText(def.name, x + l.padding + 2, line1_y, row_title_font,
                 selected ? WHITE : kTextBright);
        char bonus[96];
        snprintf(bonus, sizeof(bonus), "[%s] +%d%% %s",
                 implant_slot_name(def.slot),
                 int(def.bonus * 100.0f + 0.5f),
                 implant_bonus_label(def.slot));
        DrawText(bonus, x + l.padding + 2, line2_y, small_font, kMuted);

        char storage_text[48];
        snprintf(storage_text, sizeof(storage_text), "STORAGE x%d", owned);
        draw_right(storage_text, right_x, line2_y, small_font,
                   owned > 0 ? kText : kMuted);
        if (is_installed) {
            draw_right("INSTALLED", right_x, line1_y, small_font, kReady);
        } else if (slot_busy) {
            draw_right("SLOT BUSY", right_x, line1_y, small_font, kLocked);
        } else if (owned > 0) {
            draw_right("READY", right_x, line1_y, small_font, kAccent);
        } else {
            draw_right("-", right_x, line1_y, small_font, kMuted);
        }
    }

    if (row_count > l.rows_visible) {
        const int track_x = x + width - ui_scaled(4, s, 3);
        const int track_top = l.rows_top;
        const int track_height = l.rows_visible * l.row_height;
        DrawRectangle(track_x, track_top, ui_scaled(2, s, 1), track_height,
                      kTrack);
        const int thumb_height = std::max(
            ui_scaled(8, s, 4), track_height * l.rows_visible / row_count);
        const int max_scroll = std::max(row_count - l.rows_visible, 1);
        const int thumb_y = track_top
            + (track_height - thumb_height) * scroll_ / max_scroll;
        DrawRectangle(track_x, thumb_y, ui_scaled(2, s, 1), thumb_height,
                      kThumb);
    }

    char active[192];
    int length = snprintf(active, sizeof(active), "ACTIVE:");
    for (int i = 0; i < kImplantSlotCount; i++) {
        const implant_def* def = clone_implant_def(
            clone, static_cast<implant_slot>(i));
        if (!def) {
            continue;
        }
        length += snprintf(active + length,
                           sizeof(active) - static_cast<size_t>(length),
                           "  %s +%d%%",
                           implant_slot_name(def->slot),
                           int(def->bonus * 100.0f + 0.5f));
    }
    if (length == 7) {
        snprintf(active, sizeof(active), "ACTIVE: NO IMPLANTS");
    }
    DrawText(active, x + l.padding, l.summary_y, small_font, kAccentMuted);

    const bool can_update =
        clone_can_update_home(clone, aurels, station);
    const bool at_home = clone.home_station == station;
    const implant_def* selected_def = row_count > 0
        ? &implant_definitions()[std::clamp(selected_, 0, row_count - 1)]
        : nullptr;
    const bool can_install = selected_def
        && clone_can_install(clone, storage, station, selected_def->id);
    const bool can_remove = selected_def
        && clone_implant_in_slot(clone, selected_def->slot)
        && TextIsEqual(clone_implant_in_slot(clone, selected_def->slot),
                       selected_def->id);
    Rectangle actions[3] {};
    action_rects(l.panel, l.padding, ui_scaled(6, s, 3), l.actions[0],
                 !at_home, actions);
    int slot = 0;
    if (!at_home) {
        draw_button(actions[slot], "SET HOME STATION", can_update,
                    CheckCollisionPointRec(mouse, actions[slot]), button_font);
        slot++;
    }
    draw_button(actions[slot], "INSTALL", can_install,
                CheckCollisionPointRec(mouse, actions[slot]), button_font);
    slot++;
    draw_button(actions[slot], "REMOVE", can_remove,
                CheckCollisionPointRec(mouse, actions[slot]), button_font);
}
