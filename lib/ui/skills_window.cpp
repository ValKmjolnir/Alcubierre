#include "ui/skills_window.hpp"

#include <algorithm>
#include <cstdio>

#include "skills/skill.hpp"
#include "ui/close_button.hpp"
#include "ui/ui_metrics.hpp"

namespace {

constexpr float kPanelWidth = 560.0f;
constexpr float kPanelHeight = 500.0f;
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

void skills_window::open(const Rectangle& avoid) {
    visible_ = true;
    selected_ = 0;
    scroll_ = 0;
    dragging_ = false;
    pressed_kind_ = press_kind::none;
    pressed_index_ = -1;
    rect_ = compute_layout(avoid).panel;
}

void skills_window::close() {
    visible_ = false;
    dragging_ = false;
    pressed_kind_ = press_kind::none;
    pressed_index_ = -1;
    rect_ = {};
}

bool skills_window::captures_pointer() const {
    if (!visible_) {
        return false;
    }
    return CheckCollisionPointRec(GetMousePosition(), rect_);
}

skills_window::layout skills_window::compute_layout(
    const Rectangle& avoid) const {
    const float s = ui_metrics_current().hud_scale;
    const float margin = float(ui_scaled(int(kMargin), s));
    const float gap = float(ui_scaled(int(kPanelGap), s));
    const float screen_height = float(GetScreenHeight());
    const float desired_width = float(ui_scaled(int(kPanelWidth), s));
    const float available = avoid.x - gap - margin;
    const float width = std::max(std::min(desired_width, available), 120.0f);
    const float height = std::max(std::min(
        float(ui_scaled(int(kPanelHeight), s)),
        screen_height - 2.0f * margin),
        float(ui_scaled(160, s)));
    return layout_for({
        margin, (screen_height - height) * 0.5f, width, height
    });
}

skills_window::layout skills_window::layout_for(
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
    const int gap = ui_scaled(8, s, 4);
    const float content_width = panel.width - 2.0f * float(l.padding);
    float dequeue_width = std::max(
        float(ui_scaled(140, s, 76)), content_width * 0.26f);
    if (content_width - dequeue_width - float(gap) < 80.0f) {
        dequeue_width = std::max(
            content_width - float(gap) - 80.0f, 0.0f);
    }
    l.action = {
        panel.x + float(l.padding),
        float(action_top),
        content_width - dequeue_width - float(gap),
        float(ui_scaled(int(kActionHeight), s, 22))
    };
    l.dequeue = {
        l.action.x + l.action.width + float(gap),
        float(action_top),
        dequeue_width,
        float(ui_scaled(int(kActionHeight), s, 22))
    };
    l.row_height = ui_scaled(int(kRowHeight), s, 40);
    l.rows_bottom = action_top - ui_scaled(8, s);
    l.rows_visible = std::max(
        (l.rows_bottom - l.rows_top) / l.row_height, 1);
    return l;
}

int skills_window::row_at(const layout& l, Vector2 mouse,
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

skills_window_result skills_window::update(const skill_state& skills,
                                           const Rectangle& avoid) {
    skills_window_result result;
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
    rect_.x = std::clamp(
        rect_.x, 0.0f,
        float(std::max(screen_width - int(rect_.width), 0)));
    rect_.y = std::clamp(
        rect_.y, 0.0f,
        float(std::max(screen_height - int(rect_.height), 0)));
    layout l = layout_for(rect_);
    const Vector2 mouse = GetMousePosition();
    const int row_count = skill_definition_count();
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
        } else if (CheckCollisionPointRec(mouse, l.dequeue)) {
            pressed_kind_ = press_kind::dequeue;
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
            mouse.x - drag_offset_.x, 0.0f,
            float(std::max(screen_width - int(rect_.width), 0)));
        rect_.y = std::clamp(
            mouse.y - drag_offset_.y, 0.0f,
            float(std::max(screen_height - int(rect_.height), 0)));
        l = layout_for(rect_);
        return result;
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
    const int pressed_row = pressed_index_;
    pressed_kind_ = press_kind::none;
    pressed_index_ = -1;

    if (kind == press_kind::close && CheckCollisionPointRec(mouse, l.close)) {
        close();
        return result;
    }
    if (kind == press_kind::row) {
        const int row = row_at(l, mouse, row_count);
        if (row >= 0 && row == pressed_row) {
            selected_ = row;
        }
        return result;
    }
    if (selected_ < 0 || selected_ >= row_count) {
        return result;
    }
    if (kind == press_kind::dequeue) {
        if (CheckCollisionPointRec(mouse, l.dequeue)
            && skill_queued_levels(skills, selected_) > 0) {
            result.action = skills_window_action::dequeue;
            result.index = selected_;
        }
        return result;
    }
    if (kind != press_kind::action
        || !CheckCollisionPointRec(mouse, l.action)) {
        return result;
    }
    const int active = skill_active(skills);
    if (skill_level(skills, selected_) >= kSkillMaxLevel
        || !skill_prerequisites_met(skills, selected_)) {
        return result;
    }
    if (active < 0) {
        if (skill_can_train(skills, selected_)) {
            result.action = skills_window_action::train;
            result.index = selected_;
        }
    } else if (skill_can_queue_more(skills, selected_)) {
        result.action = skills_window_action::queue;
        result.index = selected_;
    }
    return result;
}

void skills_window::draw(const skill_state& skills) const {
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
    DrawText("SKILLS", x + l.padding,
             y + (l.header_height - title_font) / 2, title_font,
             kTextBright);

    const int row_count = skill_definition_count();
    const int active = skill_active(skills);
    char header_status[96];
    Color status_color = kMuted;
    if (active >= 0 && active < row_count) {
        const int queued = skill_queue_size(skills);
        if (queued > 0) {
            snprintf(header_status, sizeof(header_status),
                     "TRAINING  %d%%  |  QUEUE %d",
                     int(skill_progress_fraction(skills, active) * 100.0f),
                     queued);
        } else {
            snprintf(header_status, sizeof(header_status), "TRAINING  %d%%",
                     int(skill_progress_fraction(skills, active) * 100.0f));
        }
        status_color = kReady;
    } else {
        snprintf(header_status, sizeof(header_status), "NO SKILL TRAINING");
    }
    draw_right(header_status, int(l.close.x) - ui_scaled(10, s),
               y + (l.header_height - small_font) / 2, small_font,
               status_color);
    draw_close_button(l.close, CheckCollisionPointRec(mouse, l.close));

    const int right_x = int(l.panel.x + l.panel.width) - l.padding - 2;
    const skill_def* defs = skill_definitions();
    for (int visible = 0; visible < l.rows_visible; visible++) {
        const int row = scroll_ + visible;
        if (row >= row_count) {
            break;
        }
        const skill_def& def = defs[row];
        const int level = skill_level(skills, row);
        const bool is_active = row == active;
        const bool selected = row == selected_;
        const int queue_pos = skill_queue_position(skills, row);
        const int queue_levels = skill_queued_levels(skills, row);
        const bool locked = !skill_prerequisites_met(skills, row);
        const bool hovered = row_at(l, mouse, row_count) == row;
        const int row_y = l.rows_top + visible * l.row_height;
        if (selected) {
            DrawRectangle(x + 1, row_y, width - 2, l.row_height, kRowActive);
            DrawRectangle(x + 1, row_y, 2, l.row_height, kAccent);
        } else if (hovered) {
            DrawRectangle(x + 1, row_y, width - 2, l.row_height, kRowHover);
        } else if ((row % 2) == 1) {
            DrawRectangle(x + 1, row_y, width - 2, l.row_height, kRowStripe);
        }

        const int text_x = x + l.padding + 2;
        DrawText(def.name, text_x, row_y + 6, row_title_font,
                 locked ? kMuted : (selected ? WHITE : kTextBright));
        char level_text[32];
        snprintf(level_text, sizeof(level_text), "LV %d / %d",
                 level, kSkillMaxLevel);
        draw_right(level_text, right_x, row_y + 7, small_font,
                   is_active ? kReady
                             : (queue_pos > 0 ? kAccent
                                              : (level > 0 ? kText : kMuted)));
        DrawText(def.description, text_x, row_y + 24, small_font,
                 locked ? kMuted : kText);

        const float fraction = skill_progress_fraction(skills, row);
        char percent[64];
        Color percent_color = level >= kSkillMaxLevel ? kReady : kMuted;
        if (level >= kSkillMaxLevel) {
            snprintf(percent, sizeof(percent), "MAX");
        } else if (locked) {
            const skill_prerequisite* unmet = nullptr;
            for (int p = 0; p < def.prereq_count; p++) {
                if (skill_level(skills, def.prereqs[p].skill)
                    < def.prereqs[p].level) {
                    unmet = &def.prereqs[p];
                    break;
                }
            }
            if (unmet && unmet->skill >= 0 && unmet->skill < row_count) {
                snprintf(percent, sizeof(percent), "NEEDS %s %d",
                         defs[unmet->skill].name, unmet->level);
            } else {
                snprintf(percent, sizeof(percent), "LOCKED");
            }
            percent_color = kMuted;
        } else if (queue_levels > 0) {
            if (queue_levels > 1) {
                snprintf(percent, sizeof(percent), "QUEUE #%d x%d",
                         queue_pos, queue_levels);
            } else {
                snprintf(percent, sizeof(percent), "QUEUE #%d", queue_pos);
            }
            percent_color = kAccent;
        } else {
            snprintf(percent, sizeof(percent), "%d%%", int(fraction * 100.0f));
        }
        draw_right(percent, right_x, row_y + 24, small_font, percent_color);

        const int bar_x = text_x;
        const int bar_y = row_y + l.row_height - ui_scaled(12, s, 8);
        const int bar_width = width - l.padding * 2 - 4;
        const int bar_height = ui_scaled(4, s, 2);
        DrawRectangle(bar_x, bar_y, bar_width, bar_height,
                      Color { 26, 32, 42, 230 });
        const int fill = int(bar_width * fraction);
        if (fill > 0) {
            DrawRectangle(bar_x, bar_y, fill, bar_height,
                          (level >= kSkillMaxLevel || is_active)
                              ? kReady : kAccent);
        }
    }

    bool can_act = false;
    char action_label[96];
    snprintf(action_label, sizeof(action_label), "TRAIN");
    int selected_queue_levels = 0;
    if (selected_ >= 0 && selected_ < row_count) {
        selected_queue_levels = skill_queued_levels(skills, selected_);
    }
    if (selected_ < 0 || selected_ >= row_count) {
        snprintf(action_label, sizeof(action_label), "SELECT SKILL");
    } else if (skill_level(skills, selected_) >= kSkillMaxLevel) {
        snprintf(action_label, sizeof(action_label), "MAX LEVEL");
    } else if (!skill_prerequisites_met(skills, selected_)) {
        const skill_def& def = defs[selected_];
        for (int p = 0; p < def.prereq_count; p++) {
            const skill_prerequisite& req = def.prereqs[p];
            if (skill_level(skills, req.skill) < req.level) {
                if (req.skill >= 0 && req.skill < row_count) {
                    snprintf(action_label, sizeof(action_label),
                             "REQUIRES %s LV %d",
                             defs[req.skill].name, req.level);
                } else {
                    snprintf(action_label, sizeof(action_label), "LOCKED");
                }
                break;
            }
        }
    } else if (active < 0) {
        if (skill_can_train(skills, selected_)) {
            snprintf(action_label, sizeof(action_label), "TRAIN LV %d",
                     skill_level(skills, selected_) + 1);
            can_act = true;
        }
    } else if (skill_can_queue_more(skills, selected_)) {
        snprintf(action_label, sizeof(action_label), "QUEUE LV %d",
                 skill_next_queued_level(skills, selected_));
        can_act = true;
    } else if (selected_ == active) {
        snprintf(action_label, sizeof(action_label), "TRAINING");
    } else {
        snprintf(action_label, sizeof(action_label), "MAX QUEUED");
    }
    const int button_font = ui_scaled(15, s, 11);
    draw_button(l.action, action_label, can_act,
                CheckCollisionPointRec(mouse, l.action), button_font);

    char dequeue_label[48];
    if (selected_queue_levels > 0 && selected_ >= 0 && selected_ < row_count) {
        const int last_level = skill_level(skills, selected_)
            + (selected_ == active ? 1 : 0) + selected_queue_levels;
        snprintf(dequeue_label, sizeof(dequeue_label), "REMOVE LV %d",
                 last_level);
    } else {
        snprintf(dequeue_label, sizeof(dequeue_label), "NO QUEUE");
    }
    draw_button(l.dequeue, dequeue_label, selected_queue_levels > 0,
                CheckCollisionPointRec(mouse, l.dequeue),
                ui_scaled(13, s, 10));
}
