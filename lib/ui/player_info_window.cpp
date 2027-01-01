#include "ui/player_info_window.hpp"

#include <algorithm>
#include <cstdio>
#include <string>

#include "economy/economy.hpp"
#include "scenes/grid_def.hpp"
#include "ui/close_button.hpp"
#include "ui/side_bar.hpp"
#include "ui/ui_metrics.hpp"

namespace {

constexpr float kPanelWidth = 900.0f;
constexpr float kPanelHeight = 660.0f;
constexpr float kMargin = 24.0f;
constexpr float kBarGap = 16.0f;
constexpr float kPadding = 14.0f;
constexpr float kHeaderHeight = 56.0f;
constexpr float kTabHeight = 34.0f;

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
const Color kExpense { 255, 190, 90, 255 };
const Color kTab { 12, 18, 26, 230 };
const Color kTabHover { 0, 221, 255, 34 };
const Color kTabActive { 0, 221, 255, 46 };
const Color kTrack { 26, 32, 42, 210 };
const Color kCard { 14, 20, 30, 240 };
const Color kCardBorder { 0, 221, 255, 70 };
const Color kShadow { 0, 0, 0, 110 };

void draw_section(const char* title, int x, int y, int font_size) {
    DrawText(title, x, y, font_size, kAccent);
}

void draw_right(const char* text, int right_x, int y, int font_size,
                Color color) {
    DrawText(text, right_x - MeasureText(text, font_size), y, font_size,
             color);
}

void draw_fit_text(const char* text, int x, int y, int max_width,
                   int font_size, int min_font, Color color) {
    int font = font_size;
    while (font > min_font && MeasureText(text, font) > max_width) {
        font--;
    }
    DrawText(text, x, y, font, color);
}

std::string station_display_name(scene_id station) {
    const grid_def& def = grid_def_for(station);
    return std::string(def.system) + " " + def.site;
}

std::string format_clock(double seconds) {
    const int total = std::max(0, static_cast<int>(seconds));
    const int hours = total / 3600;
    const int minutes = (total / 60) % 60;
    const int secs = total % 60;
    char out[32];
    snprintf(out, sizeof(out), "%02d:%02d:%02d", hours, minutes, secs);
    return out;
}

}

void player_info_window::open() {
    visible_ = true;
    tab_ = tab::overview;
    dragging_ = false;
    pressed_kind_ = press_kind::none;
    pressed_index_ = -1;
    skills_tree_.reset();
    rect_ = compute_layout().panel;
}

void player_info_window::close() {
    visible_ = false;
    dragging_ = false;
    pressed_kind_ = press_kind::none;
    pressed_index_ = -1;
    rect_ = {};
}

bool player_info_window::captures_pointer() const {
    if (!visible_) {
        return false;
    }
    if (dragging_ || pressed_kind_ != press_kind::none
        || skills_tree_.interacting()) {
        return true;
    }
    return CheckCollisionPointRec(GetMousePosition(), rect_);
}

player_info_window::layout player_info_window::compute_layout() const {
    const float s = ui_metrics_current().hud_scale;
    const float margin = float(ui_scaled(int(kMargin), s));
    const float bar_gap = float(ui_scaled(int(kBarGap), s, 6));
    const float bar_width = float(side_bar::width());
    const float screen_width = float(GetScreenWidth());
    const float screen_height = float(GetScreenHeight());
    const float available_width = std::max(
        screen_width - bar_width - bar_gap - margin, 120.0f);
    const float width = std::max(std::min(
        float(ui_scaled(int(kPanelWidth), s)), available_width), 120.0f);
    const float max_height = std::max(screen_height - 2.0f * margin, 1.0f);
    const float min_height = std::min(
        float(ui_scaled(220, s)), max_height);
    const float height = std::max(std::min(
        float(ui_scaled(int(kPanelHeight), s)), max_height), min_height);
    return layout_for({
        bar_width + bar_gap,
        (screen_height - height) * 0.5f,
        width,
        height
    });
}

player_info_window::layout player_info_window::layout_for(
    const Rectangle& panel) const {
    const float s = ui_metrics_current().hud_scale;
    layout l;
    l.panel = panel;
    l.padding = ui_scaled(int(kPadding), s);
    l.header_height = ui_scaled(int(kHeaderHeight), s);
    l.tab_height = ui_scaled(int(kTabHeight), s, 20);
    l.close = close_button_rect(panel);

    const int tab_gap = ui_scaled(6, s, 3);
    const int tab_top = int(panel.y) + l.header_height
        + ui_scaled(4, s, 2);
    const float content_width = panel.width - 2.0f * float(l.padding);
    const float tab_width = (content_width - float(tab_gap) * 3.0f) / 4.0f;
    for (int i = 0; i < 4; i++) {
        l.tabs[i] = {
            panel.x + float(l.padding)
                + float(i) * (tab_width + float(tab_gap)),
            float(tab_top),
            tab_width,
            float(l.tab_height)
        };
    }
    const int content_top = tab_top + l.tab_height + ui_scaled(10, s, 4);
    const int content_bottom = int(panel.y + panel.height) - l.padding;
    l.content = {
        panel.x + float(l.padding),
        float(content_top),
        content_width,
        float(std::max(content_bottom - content_top, 1))
    };
    return l;
}

Rectangle player_info_window::tree_area(const layout& l) const {
    const float s = ui_metrics_current().hud_scale;
    const int status_height = ui_scaled(24, s, 16);
    return {
        l.content.x,
        l.content.y + float(status_height),
        l.content.width,
        std::max(l.content.height - float(status_height), 1.0f)
    };
}

player_info_result player_info_window::update(
    const skill_state& skills, const clone_state& clone,
    const player_info_context& ctx) {
    (void)clone;
    (void)ctx;
    player_info_result result;
    if (!visible_) {
        return result;
    }
    const layout initial = compute_layout();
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
            for (int i = 0; i < 4; i++) {
                if (CheckCollisionPointRec(mouse, l.tabs[i])) {
                    pressed_kind_ = press_kind::tab;
                    pressed_index_ = i;
                    break;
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
        return result;
    }

    if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
        const press_kind kind = pressed_kind_;
        const int pressed = pressed_index_;
        pressed_kind_ = press_kind::none;
        pressed_index_ = -1;
        if (kind == press_kind::close
            && CheckCollisionPointRec(mouse, l.close)) {
            close();
            return result;
        }
        if (kind == press_kind::tab && pressed >= 0 && pressed < 4
            && CheckCollisionPointRec(mouse, l.tabs[pressed])) {
            tab_ = static_cast<tab>(pressed);
            l = layout_for(rect_);
        }
    }

    if (tab_ == tab::skills) {
        const skills_tree_result tree = skills_tree_.update(
            skills, tree_area(l));
        switch (tree.action) {
        case skills_tree_action::train:
            result.action = player_info_action::train_skill;
            result.skill_index = tree.index;
            break;
        case skills_tree_action::queue:
            result.action = player_info_action::queue_skill;
            result.skill_index = tree.index;
            break;
        case skills_tree_action::dequeue:
            result.action = player_info_action::dequeue_skill;
            result.skill_index = tree.index;
            break;
        case skills_tree_action::none:
            break;
        }
    }
    return result;
}

void player_info_window::draw_overview(
    const skill_state& skills, const clone_state& clone,
    const player_info_context& ctx, const Rectangle& area) const {
    const float s = ui_metrics_current().hud_scale;
    const int section_font = ui_scaled(11, s, 9);
    const int label_font = ui_scaled(12, s, 9);
    const int value_font = ui_scaled(13, s, 9);
    const int small_font = ui_scaled(10, s, 8);
    const int big_font = ui_scaled(30, s, 18);
    const int row_height = ui_scaled(24, s, 16);
    const int x = int(area.x);
    const int right = int(area.x + area.width);
    const int bottom = int(area.y + area.height);
    const int section_step = ui_scaled(22, s, 14);
    const int gap = ui_scaled(10, s, 5);
    int top = int(area.y);

    draw_section("IDENTITY", x, top, section_font);
    top += section_step;
    DrawText("SHIP", x, top, label_font, kMuted);
    draw_right(ctx.ship_name && ctx.ship_name[0] ? ctx.ship_name : "--",
               right, top - 1, value_font, kText);
    top += row_height;
    char location[192];
    snprintf(location, sizeof(location), "%s  /  %s  /  %s",
             ctx.region ? ctx.region : "--",
             ctx.system ? ctx.system : "--",
             ctx.site ? ctx.site : "--");
    DrawText("LOCATION", x, top, label_font, kMuted);
    draw_fit_text(location, x + ui_scaled(110, s, 64), top - 1,
                  right - x - ui_scaled(110, s, 64), value_font, 8, kText);
    top += row_height + gap;
    DrawRectangle(x, top, int(area.width), 1, kDivider);
    top += gap;

    draw_section("WALLET", x, top, section_font);
    top += section_step;
    char money[32];
    snprintf(money, sizeof(money), "%d", ctx.aurels);
    DrawText(money, x, top, big_font, kTextBright);
    DrawText("AURELS", x + MeasureText(money, big_font)
                 + ui_scaled(10, s, 6),
             top + big_font - small_font - ui_scaled(3, s, 1),
             small_font, kAccentMuted);
    top += big_font + gap;
    DrawRectangle(x, top, int(area.width), 1, kDivider);
    top += gap;

    draw_section("SKILL TRAINING", x, top, section_font);
    top += section_step;
    const int active = skill_active(skills);
    const int skill_count = skill_definition_count();
    if (active >= 0 && active < skill_count) {
        const skill_def& def = skill_definitions()[active];
        const int level = skill_level(skills, active);
        char left[96];
        snprintf(left, sizeof(left), "%s  LV %d  ->  LV %d",
                 def.name, level, std::min(level + 1, kSkillMaxLevel));
        draw_fit_text(left, x, top, int(area.width) - ui_scaled(80, s, 50),
                      value_font, 8, kTextBright);
        char percent[24];
        snprintf(percent, sizeof(percent), "%d%%",
                 int(skill_progress_fraction(skills, active) * 100.0f));
        draw_right(percent, right, top, value_font, kReady);
        top += value_font + ui_scaled(6, s, 3);
        const int bar_height = ui_scaled(6, s, 4);
        DrawRectangle(x, top, int(area.width), bar_height, kTrack);
        DrawRectangle(x, top, int(area.width
                         * skill_progress_fraction(skills, active)),
                      bar_height, kReady);
        top += bar_height + ui_scaled(6, s, 3);
        char queue[64];
        const int queued = skill_queue_size(skills);
        if (queued > 0) {
            snprintf(queue, sizeof(queue), "QUEUE: %d LEVEL(S)", queued);
        } else {
            snprintf(queue, sizeof(queue), "QUEUE: EMPTY");
        }
        DrawText(queue, x, top, small_font, kMuted);
        top += small_font + gap;
    } else {
        DrawText("NO SKILL TRAINING", x, top, value_font, kMuted);
        top += value_font + gap;
    }
    DrawRectangle(x, top, int(area.width), 1, kDivider);
    top += gap;

    draw_section("IMPLANTS", x, top, section_font);
    top += section_step;
    const int implant_row = ui_scaled(22, s, 15);
    const int slot_column = ui_scaled(130, s, 80);
    for (int i = 0; i < kImplantSlotCount; i++) {
        if (top + implant_row > bottom) {
            break;
        }
        const implant_slot slot = static_cast<implant_slot>(i);
        const implant_def* def = clone_implant_def(clone, slot);
        DrawText(implant_slot_name(slot), x, top, small_font, kMuted);
        const int name_x = x + slot_column;
        if (def) {
            draw_fit_text(def->name, name_x, top - 1,
                          right - name_x - ui_scaled(60, s, 40),
                          label_font, 8, kText);
            char bonus[24];
            snprintf(bonus, sizeof(bonus), "+%d%%",
                     int(def->bonus * 100.0f + 0.5f));
            draw_right(bonus, right, top - 1, label_font, kReady);
        } else {
            DrawText("EMPTY", name_x, top, small_font, kMuted);
        }
        top += implant_row;
    }
}

void player_info_window::draw_skills(const skill_state& skills,
                                     const layout& l) const {
    const float s = ui_metrics_current().hud_scale;
    const int small_font = ui_scaled(11, s, 9);
    const int x = int(l.content.x);
    const int right = int(l.content.x + l.content.width);
    const int y = int(l.content.y);
    const int active = skill_active(skills);
    const int skill_count = skill_definition_count();
    if (active >= 0 && active < skill_count) {
        const skill_def& def = skill_definitions()[active];
        const int level = skill_level(skills, active);
        char left[128];
        snprintf(left, sizeof(left), "TRAINING  %s  LV %d  ->  LV %d",
                 def.name, level, std::min(level + 1, kSkillMaxLevel));
        const int queued = skill_queue_size(skills);
        char right_text[64];
        if (queued > 0) {
            snprintf(right_text, sizeof(right_text), "%d%%   |   QUEUE %d",
                     int(skill_progress_fraction(skills, active) * 100.0f),
                     queued);
        } else {
            snprintf(right_text, sizeof(right_text), "%d%%",
                     int(skill_progress_fraction(skills, active) * 100.0f));
        }
        const int right_width = MeasureText(right_text, small_font)
            + ui_scaled(10, s, 6);
        draw_fit_text(left, x, y, int(l.content.width) - right_width,
                      small_font, 8, kReady);
        draw_right(right_text, right, y, small_font, kReady);
    } else {
        DrawText("NO SKILL TRAINING", x, y, small_font, kMuted);
    }
    skills_tree_.draw(skills, tree_area(l));
}

void player_info_window::draw_implants(const clone_state& clone,
                                       const Rectangle& area) const {
    const float s = ui_metrics_current().hud_scale;
    const int section_font = ui_scaled(11, s, 9);
    const int row_title_font = ui_scaled(14, s, 10);
    const int small_font = ui_scaled(10, s, 8);
    const int x = int(area.x);
    const int right = int(area.x + area.width);
    const int bottom = int(area.y + area.height);
    const int section_step = ui_scaled(24, s, 15);
    int top = int(area.y);

    draw_section("IMPLANTS", x, top, section_font);
    const std::string home = station_display_name(clone.home_station);
    char home_text[128];
    snprintf(home_text, sizeof(home_text), "HOME CLONE: %s", home.c_str());
    draw_right(home_text, right, top, small_font, kAccentMuted);
    top += section_step;

    const int footer_height = ui_scaled(24, s, 15);
    const int gap = ui_scaled(6, s, 3);
    const int available = std::max(bottom - top - footer_height, 1);
    int row_height = available / kImplantSlotCount;
    if (row_height > ui_scaled(64, s, 40)) {
        row_height = ui_scaled(64, s, 40);
    }
    if (row_height < ui_scaled(32, s, 22)) {
        row_height = ui_scaled(32, s, 22);
    }
    for (int i = 0; i < kImplantSlotCount; i++) {
        const Rectangle row = {
            area.x, float(top + i * row_height), area.width,
            float(row_height - gap)
        };
        if (row.y + row.height > float(bottom)) {
            break;
        }
        const implant_slot slot = static_cast<implant_slot>(i);
        const implant_def* def = clone_implant_def(clone, slot);
        DrawRectangleRec(row, kCard);
        DrawRectangleLinesEx(row, 1.0f, kCardBorder);
        const int text_x = int(row.x) + ui_scaled(10, s, 5);
        const int text_right = int(row.x + row.width) - ui_scaled(10, s, 5);
        const int line1_y = int(row.y) + ui_scaled(5, s, 2);
        const int line2_y = int(row.y + row.height) - small_font
            - ui_scaled(6, s, 3);

        char slot_text[48];
        snprintf(slot_text, sizeof(slot_text), "%s SLOT",
                 implant_slot_name(slot));
        DrawText(slot_text, text_x, line1_y, small_font, kAccentMuted);
        char bonus_label[96];
        snprintf(bonus_label, sizeof(bonus_label), "BONUS: %s",
                 implant_bonus_label(slot));
        draw_right(bonus_label, text_right, line2_y, small_font, kMuted);

        if (def) {
            const int slot_width = MeasureText(slot_text, small_font)
                + ui_scaled(12, s, 6);
            draw_fit_text(def->name, text_x + slot_width, line1_y - 2,
                          text_right - text_x - slot_width
                              - ui_scaled(70, s, 44),
                          row_title_font, 8, kTextBright);
            char bonus[48];
            snprintf(bonus, sizeof(bonus), "+%d%%",
                     int(def->bonus * 100.0f + 0.5f));
            draw_right(bonus, text_right, line1_y - 1, row_title_font,
                       kReady);
            DrawText(def->description, text_x, line2_y, small_font,
                     kText);
        } else {
            const int slot_width = MeasureText(slot_text, small_font)
                + ui_scaled(12, s, 6);
            DrawText("NO IMPLANT INSTALLED", text_x + slot_width,
                     line1_y, small_font, kMuted);
            DrawText("--", text_x, line2_y, small_font, kMuted);
        }
    }
    draw_fit_text(
        "INSTALL OR REMOVE IMPLANTS AT A STATION CLONE BAY",
        x, std::max(bottom - footer_height, top), int(area.width),
        small_font, 8, kMuted);
}

void player_info_window::draw_trades(const market_state* market,
                                     const Rectangle& area) const {
    const float s = ui_metrics_current().hud_scale;
    const int section_font = ui_scaled(11, s, 9);
    const int label_font = ui_scaled(12, s, 9);
    const int small_font = ui_scaled(10, s, 8);
    const int x = int(area.x);
    const int right = int(area.x + area.width);
    const int bottom = int(area.y + area.height);
    const int section_step = ui_scaled(22, s, 14);
    int top = int(area.y);

    draw_section("RECENT TRADES", x, top, section_font);
    if (market) {
        const std::string clock = "MARKET TIME " + format_clock(market->clock);
        draw_right(clock.c_str(), right, top, small_font, kAccentMuted);
    }
    top += section_step;
    if (!market || market->history.empty()) {
        DrawText("NO RECENT TRADES", x, top, label_font, kMuted);
        return;
    }

    const int row_height = ui_scaled(30, s, 20);
    const int line_x = x + ui_scaled(84, s, 54);
    const int dot_radius = ui_scaled(3, s, 2);
    const int text_x = line_x + ui_scaled(14, s, 8);
    const int count = int(market->history.size());
    const int rows = std::min(
        count, std::max((bottom - top) / row_height, 0));
    if (rows <= 0) {
        return;
    }
    if (rows > 1) {
        DrawRectangle(line_x, top + row_height / 2, 1,
                      (rows - 1) * row_height, kDivider);
    }
    for (int i = 0; i < rows; i++) {
        const market_trade& trade =
            market->history[static_cast<size_t>(count - 1 - i)];
        const int row_y = top + i * row_height;
        const int mid_y = row_y + row_height / 2;
        const bool repair =
            trade.kind == market_trade_kind::repair;
        const Color side_color = repair
            ? kExpense
            : trade.side == order_side::buy ? kAccent : kReady;
        const std::string time = format_clock(trade.timestamp);
        draw_right(time.c_str(), line_x - ui_scaled(10, s, 6),
                   mid_y - small_font / 2, small_font, kMuted);
        DrawCircleV({ float(line_x), float(mid_y) }, float(dot_radius),
                    side_color);

        const item_def* item =
            repair ? nullptr : find_item(trade.item_id.c_str());
        const char* name = item ? item->name : trade.item_id.c_str();
        char line[160];
        if (repair) {
            snprintf(line, sizeof(line), "REPAIR  %s", name);
        } else {
            snprintf(line, sizeof(line), "%s  %s  x%d  @ %d",
                     trade.side == order_side::buy ? "BUY" : "SELL",
                     name, trade.quantity, trade.price);
        }
        char total_text[48];
        snprintf(total_text, sizeof(total_text), "%d AURELS",
                 trade.price * trade.quantity);
        const int total_width =
            MeasureText(total_text, small_font) + ui_scaled(10, s, 6);
        draw_fit_text(line, text_x, row_y + ui_scaled(2, s, 1),
                      right - total_width - text_x, label_font, 8,
                      side_color);
        draw_right(total_text, right, row_y + ui_scaled(3, s, 1),
                   small_font, kText);
        const std::string station = station_display_name(trade.station);
        DrawText(station.c_str(), text_x, row_y + ui_scaled(16, s, 11),
                 small_font, kMuted);
    }
}

void player_info_window::draw(const skill_state& skills,
                              const clone_state& clone,
                              const player_info_context& ctx) const {
    if (!visible_) {
        return;
    }
    const float s = ui_metrics_current().hud_scale;
    const layout l = layout_for(rect_);
    const Vector2 mouse = GetMousePosition();
    const int title_font = ui_scaled(18, s, 12);
    const int tab_font = ui_scaled(13, s, 10);
    const int x = int(l.panel.x);
    const int y = int(l.panel.y);
    const int width = int(l.panel.width);
    const int height = int(l.panel.height);

    DrawRectangle(x + 3, y + 3, width, height, kShadow);
    DrawRectangleRec(l.panel, kBackground);
    DrawRectangle(x, y, width, l.header_height, kHeaderFill);
    DrawRectangleLinesEx(l.panel, 1.0f, kBorder);
    DrawRectangle(x, y + l.header_height - 1, width, 1, kDivider);
    DrawText("PLAYER INFORMATION", x + l.padding,
             y + (l.header_height - title_font) / 2, title_font,
             kTextBright);
    draw_close_button(l.close, CheckCollisionPointRec(mouse, l.close));

    const char* tab_labels[] = {
        "OVERVIEW", "SKILLS", "IMPLANTS", "TRADES"
    };
    for (int i = 0; i < 4; i++) {
        const Rectangle rect = l.tabs[i];
        const bool selected = i == int(tab_);
        const bool hovered = CheckCollisionPointRec(mouse, rect);
        DrawRectangleRec(rect, selected ? kTabActive
            : hovered ? kTabHover : kTab);
        DrawRectangleLinesEx(rect, 1.0f,
                             selected ? kAccent
                             : hovered ? kBorder : kCardBorder);
        const int label_width = MeasureText(tab_labels[i], tab_font);
        DrawText(tab_labels[i],
                 int(rect.x + (rect.width - label_width) * 0.5f),
                 int(rect.y + (rect.height - tab_font) * 0.5f),
                 tab_font,
                 selected ? WHITE : (hovered ? kAccent : kText));
    }

    switch (tab_) {
    case tab::overview:
        draw_overview(skills, clone, ctx, l.content);
        break;
    case tab::skills:
        draw_skills(skills, l);
        break;
    case tab::implants:
        draw_implants(clone, l.content);
        break;
    case tab::trades:
        draw_trades(ctx.market, l.content);
        break;
    }
}
