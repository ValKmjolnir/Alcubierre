#include "ui/mission_window.hpp"

#include <algorithm>
#include <cstdio>

#include "economy/economy.hpp"
#include "missions/mission.hpp"
#include "ui/close_button.hpp"
#include "ui/ui_metrics.hpp"

namespace {

constexpr float kPanelWidth = 540.0f;
constexpr float kPanelHeight = 470.0f;
constexpr float kMargin = 24.0f;
constexpr float kPanelGap = 16.0f;
constexpr float kPadding = 14.0f;
constexpr float kHeaderHeight = 54.0f;
constexpr float kRowHeight = 64.0f;
constexpr float kActionHeight = 36.0f;

const Color kBackground { 10, 14, 20, 236 };
const Color kHeaderFill { 0, 221, 255, 28 };
const Color kBorder { 0, 221, 255, 110 };
const Color kDivider { 0, 221, 255, 70 };
const Color kAccent { 0, 221, 255, 255 };
const Color kText { 200, 212, 226, 255 };
const Color kTextBright { 236, 245, 255, 255 };
const Color kMuted { 128, 140, 154, 255 };
const Color kReady { 120, 255, 180, 255 };
const Color kRowHover { 20, 30, 42, 180 };
const Color kRowActive { 0, 221, 255, 26 };
const Color kRowStripe { 20, 30, 42, 90 };
const Color kButton { 12, 18, 26, 230 };
const Color kButtonHover { 0, 221, 255, 45 };
const Color kButtonDisabled { 8, 12, 18, 160 };
const Color kShadow { 0, 0, 0, 110 };

const char* status_text(mission_status status) {
    switch (status) {
    case mission_status::available: return "AVAILABLE";
    case mission_status::active: return "ACTIVE";
    case mission_status::ready: return "READY";
    case mission_status::completed: return "COMPLETED";
    }
    return "";
}

Color status_color(mission_status status) {
    switch (status) {
    case mission_status::available: return kAccent;
    case mission_status::active: return kText;
    case mission_status::ready: return kReady;
    case mission_status::completed: return kMuted;
    }
    return kText;
}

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

}

void mission_window::open(const Rectangle& avoid) {
    visible_ = true;
    selected_ = 0;
    scroll_ = 0;
    dragging_ = false;
    pressed_kind_ = press_kind::none;
    pressed_index_ = -1;
    rect_ = compute_layout(avoid).panel;
}

void mission_window::close() {
    visible_ = false;
    dragging_ = false;
    pressed_kind_ = press_kind::none;
    pressed_index_ = -1;
    rect_ = {};
}

bool mission_window::captures_pointer() const {
    if (!visible_) {
        return false;
    }
    return CheckCollisionPointRec(GetMousePosition(), rect_);
}

mission_window::layout mission_window::compute_layout(
    const Rectangle& avoid) const {
    const float s = ui_metrics_current().hud_scale;
    const float margin = float(ui_scaled(int(kMargin), s));
    const float gap = float(ui_scaled(int(kPanelGap), s));
    const float screen_width = float(GetScreenWidth());
    const float screen_height = float(GetScreenHeight());
    const float desired_width = float(ui_scaled(int(kPanelWidth), s));
    const float left = float(ui_window_left_limit()) + margin;
    const float available = avoid.x - gap - left;
    const float width = std::max(std::min(desired_width, available), 120.0f);
    const float height = std::max(std::min(
        float(ui_scaled(int(kPanelHeight), s)),
        screen_height - 2.0f * margin),
        float(ui_scaled(180, s)));
    return layout_for({
        left, (screen_height - height) * 0.5f, width, height
    });
}

mission_window::layout mission_window::layout_for(
    const Rectangle& panel) const {
    const float s = ui_metrics_current().hud_scale;
    layout l;
    l.panel = panel;
    l.padding = ui_scaled(int(kPadding), s);
    l.header_height = ui_scaled(int(kHeaderHeight), s);
    l.close = close_button_rect(panel);
    l.rows_top = int(panel.y) + l.header_height + l.padding;
    const int action_top = int(panel.y + panel.height) - l.padding
        - ui_scaled(int(kActionHeight), s, 22);
    l.action = {
        panel.x + l.padding,
        float(action_top),
        panel.width - 2.0f * l.padding,
        float(ui_scaled(int(kActionHeight), s, 22))
    };
    l.row_height = ui_scaled(int(kRowHeight), s, 40);
    l.rows_bottom = action_top - ui_scaled(8, s);
    l.rows_visible = std::max(
        (l.rows_bottom - l.rows_top) / l.row_height, 1);
    return l;
}

int mission_window::row_at(const layout& l, Vector2 mouse,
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

mission_window_result mission_window::update(
    const mission_state& missions, const station_storage& storage,
    const reputation_state& reputation, const Rectangle& avoid) {
    mission_window_result result;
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
    const Vector2 mouse = GetMousePosition();
    const int row_count = mission_definition_count();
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
        } else if (CheckCollisionPointRec(mouse, l.action)) {
            pressed_kind_ = press_kind::action;
        } else {
            const int row = row_at(l, mouse, row_count);
            if (row >= 0) {
                pressed_kind_ = press_kind::row;
                pressed_index_ = row;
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
    if (kind != press_kind::action
        || !CheckCollisionPointRec(mouse, l.action)
        || selected_ < 0 || selected_ >= row_count) {
        return result;
    }

    const mission_status status =
        mission_status_for(missions, selected_, storage);
    if (status == mission_status::available
        && mission_can_accept(missions, selected_, reputation)) {
        result.action = mission_window_action::accept;
        result.index = selected_;
    } else if (status == mission_status::ready) {
        result.action = mission_window_action::claim;
        result.index = selected_;
    }
    return result;
}

void mission_window::draw(const mission_state& missions,
                          const station_storage& storage,
                          const reputation_state& reputation) const {
    if (!visible_) {
        return;
    }
    const float s = ui_metrics_current().hud_scale;
    const layout l = layout_for(rect_);
    const Vector2 mouse = GetMousePosition();
    const int title_font = ui_scaled(18, s, 12);
    const int row_title_font = ui_scaled(14, s, 10);
    const int small_font = ui_scaled(11, s, 9);
    const int x = int(l.panel.x);
    const int y = int(l.panel.y);
    const int width = int(l.panel.width);
    const int height = int(l.panel.height);

    DrawRectangle(x + 3, y + 3, width, height, kShadow);
    DrawRectangleRec(l.panel, kBackground);
    DrawRectangle(x, y, width, l.header_height, kHeaderFill);
    DrawRectangleLinesEx(l.panel, 1.0f, kBorder);
    DrawRectangle(x, y + l.header_height - 1, width, 1, kDivider);
    DrawText("AGENT MISSIONS", x + l.padding,
             y + (l.header_height - title_font) / 2, title_font,
             kTextBright);
    draw_close_button(l.close, CheckCollisionPointRec(mouse, l.close));

    const int row_count = mission_definition_count();
    const mission_def* defs = mission_definitions();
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

        const mission_def& def = defs[index];
        const mission_status status =
            mission_status_for(missions, index, storage);
        const bool unlocked = mission_unlocked(def, reputation);
        const bool locked = status == mission_status::available && !unlocked;
        const int progress = mission_progress(missions, index, storage);
        const int text_x = int(l.panel.x) + l.padding + 2;
        DrawText(def.title, text_x, row_y + 6, row_title_font,
                 selected ? WHITE : kTextBright);
        if (locked) {
            draw_right("LOCKED", right_x, row_y + 7, small_font,
                       Color { 255, 190, 90, 255 });
        } else {
            draw_right(status_text(status), right_x, row_y + 7, small_font,
                       status_color(status));
        }
        DrawText(def.description, text_x, row_y + 25, small_font, kText);

        char detail[128];
        const char* faction = faction_short_name(def.faction);
        if (locked) {
            snprintf(detail, sizeof(detail), "[%s] NEEDS STANDING %.1f",
                     faction, def.min_standing / 10.0);
        } else if (def.kind == mission_kind::combat) {
            snprintf(detail, sizeof(detail), "[%s] PROGRESS %d / %d",
                     faction, progress, def.required_count);
        } else {
            snprintf(detail, sizeof(detail), "[%s] DELIVERED %d / %d",
                     faction, progress, def.required_count);
        }
        char reward[160];
        const int reward_aurels = mission_reward(def, reputation);
        if (def.reward_item && def.reward_item_count > 0) {
            const item_def* reward_item = find_item(def.reward_item);
            snprintf(reward, sizeof(reward), "REWARD %d AURELS + %dx %s",
                     reward_aurels, def.reward_item_count,
                     reward_item ? reward_item->name : def.reward_item);
        } else {
            snprintf(reward, sizeof(reward), "REWARD %d AURELS",
                     reward_aurels);
        }
        const int detail_y = row_y + 42;
        DrawText(detail, text_x, detail_y, small_font, kMuted);
        draw_right(reward, right_x, detail_y, small_font, kAccent);
    }

    const bool can_act = selected_ >= 0 && selected_ < row_count
        && (mission_can_accept(missions, selected_, reputation)
            || mission_status_for(missions, selected_, storage)
                == mission_status::ready);
    const char* label = "ACCEPT";
    if (selected_ >= 0 && selected_ < row_count) {
        const mission_status status =
            mission_status_for(missions, selected_, storage);
        const bool locked = status == mission_status::available
            && !mission_unlocked(defs[selected_], reputation);
        if (locked) {
            label = "LOCKED";
        } else if (status == mission_status::ready) {
            label = "CLAIM";
        } else if (status == mission_status::active) {
            label = "IN PROGRESS";
        } else if (status == mission_status::completed) {
            label = "COMPLETED";
        }
    }
    draw_button(l.action, label, can_act,
                CheckCollisionPointRec(mouse, l.action),
                ui_scaled(15, s, 11));
}
