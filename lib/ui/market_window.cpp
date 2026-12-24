#include "ui/market_window.hpp"

#include <algorithm>
#include <cstdio>

#include "economy/economy.hpp"
#include "ship/ship_class.hpp"
#include "ship/station_storage.hpp"
#include "ui/close_button.hpp"
#include "ui/ui_metrics.hpp"

namespace {

constexpr float kPanelWidth = 620.0f;
constexpr float kPanelHeight = 520.0f;
constexpr float kMargin = 24.0f;
constexpr float kPanelGap = 16.0f;
constexpr float kPadding = 14.0f;
constexpr float kHeaderHeight = 58.0f;
constexpr float kTabsHeight = 30.0f;
constexpr float kColumnHeaderHeight = 18.0f;
constexpr float kRowHeight = 22.0f;
constexpr float kActionHeight = 36.0f;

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
const Color kRowStripe { 20, 30, 42, 90 };
const Color kButton { 12, 18, 26, 230 };
const Color kButtonHover { 0, 221, 255, 45 };
const Color kButtonDisabled { 8, 12, 18, 160 };
const Color kTrack { 26, 32, 42, 210 };
const Color kThumb { 0, 221, 255, 140 };
const Color kShadow { 0, 0, 0, 110 };

void draw_right(const char* text, int right_x, int y, int font_size,
                Color color) {
    DrawText(text, right_x - MeasureText(text, font_size), y, font_size,
             color);
}

const char* output_name_for(const char* output_id) {
    if (const item_def* item = find_item(output_id)) {
        return item->name;
    }
    if (const ship_class_def* cls = find_ship_class(output_id)) {
        return cls->name;
    }
    return output_id;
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

}

void market_window::open(const Rectangle& avoid) {
    visible_ = true;
    tab_ = tab::market;
    selected_ = 0;
    scroll_ = 0;
    dragging_ = false;
    pressed_kind_ = press_kind::none;
    pressed_index_ = -1;
    rect_ = compute_layout(avoid).panel;
}

void market_window::close() {
    visible_ = false;
    dragging_ = false;
    pressed_kind_ = press_kind::none;
    pressed_index_ = -1;
    rect_ = {};
}

bool market_window::captures_pointer() const {
    if (!visible_) {
        return false;
    }
    return CheckCollisionPointRec(GetMousePosition(), rect_);
}

market_window::layout market_window::compute_layout(
    const Rectangle& avoid) const {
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
        float(ui_scaled(180, s)));

    return layout_for({
        margin, (screen_height - height) * 0.5f, width, height
    });
}

market_window::layout market_window::layout_for(
    const Rectangle& panel) const {
    const float s = ui_metrics_current().hud_scale;
    layout l;
    l.panel = panel;
    l.padding = ui_scaled(int(kPadding), s);
    l.header_height = ui_scaled(int(kHeaderHeight), s);
    l.tabs_height = ui_scaled(int(kTabsHeight), s, 18);
    l.column_header_height = ui_scaled(int(kColumnHeaderHeight), s, 12);
    l.row_height = ui_scaled(int(kRowHeight), s, 13);

    l.close = close_button_rect(l.panel);

    const float tab_gap = float(ui_scaled(6, s, 3));
    const float tab_width =
        (l.panel.width - 2.0f * l.padding - tab_gap * 2.0f) / 3.0f;
    l.tabs_top = int(l.panel.y) + l.header_height
        + ui_scaled(int(kPadding), s) / 2;
    l.tab_market = { l.panel.x + l.padding, float(l.tabs_top),
                     tab_width, float(l.tabs_height) };
    l.tab_refinery = { l.panel.x + l.padding + tab_width + tab_gap,
                       float(l.tabs_top), tab_width, float(l.tabs_height) };
    l.tab_industry = {
        l.panel.x + l.padding + 2.0f * (tab_width + tab_gap),
        float(l.tabs_top), tab_width, float(l.tabs_height) };

    const int action_top = int(l.panel.y + l.panel.height) - l.padding
        - ui_scaled(int(kActionHeight), s, 22);
    l.action_count = tab_ == tab::market ? 4
        : tab_ == tab::industry ? 2 : 1;
    const float action_gap = float(ui_scaled(6, s, 3));
    const float action_width = (l.panel.width - 2.0f * l.padding
                                - action_gap * float(l.action_count - 1))
        / float(l.action_count);
    const float action_height = float(ui_scaled(int(kActionHeight), s, 22));
    for (int i = 0; i < l.action_count; i++) {
        l.actions[i] = {
            l.panel.x + l.padding
                + float(i) * (action_width + action_gap),
            float(action_top),
            action_width,
            action_height
        };
    }

    l.rows_top = l.tabs_top + l.tabs_height + l.column_header_height
        + ui_scaled(4, s);
    const int status_height = tab_ == tab::industry
        ? ui_scaled(20, s, 12) : 0;
    l.rows_bottom = action_top - ui_scaled(8, s) - status_height;
    l.rows_visible = std::max(
        (l.rows_bottom - l.rows_top) / l.row_height, 0);

    const int content_right = int(l.panel.x + l.panel.width) - l.padding;
    l.content_right = content_right;
    l.owned_right = content_right - ui_scaled(2, s);
    const int owned_w = ui_scaled(44, s, 26);
    const int sell_w = ui_scaled(46, s, 28);
    const int buy_w = ui_scaled(46, s, 28);
    l.sell_right = l.owned_right - owned_w;
    l.buy_right = l.sell_right - sell_w;
    l.type_right = l.buy_right - buy_w;
    l.item_left = int(l.panel.x) + l.padding + ui_scaled(2, s);
    return l;
}

int market_window::row_at(const layout& l, Vector2 mouse,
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

market_window_result market_window::update(const station_storage& storage,
                                           const manufacturing_state& manufacturing,
                                           scene_id station, int aurels,
                                           const Rectangle& avoid) {
    market_window_result result;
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
    const int row_count = tab_ == tab::market
        ? item_catalog_size()
        : tab_ == tab::refinery ? refinery_recipe_count()
                                : blueprint_recipe_count();
    if (row_count > 0) {
        selected_ = std::clamp(selected_, 0, row_count - 1);
    } else {
        selected_ = 0;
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
            drag_offset_ = {
                mouse.x - rect_.x,
                mouse.y - rect_.y
            };
        } else if (CheckCollisionPointRec(mouse, l.tab_market)) {
            pressed_kind_ = press_kind::tab_market;
        } else if (CheckCollisionPointRec(mouse, l.tab_refinery)) {
            pressed_kind_ = press_kind::tab_refinery;
        } else if (CheckCollisionPointRec(mouse, l.tab_industry)) {
            pressed_kind_ = press_kind::tab_industry;
        } else {
            bool action_pressed = false;
            for (int i = 0; i < l.action_count; i++) {
                if (CheckCollisionPointRec(mouse, l.actions[i])) {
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
            mouse.x - drag_offset_.x, 0.0f,
            float(std::max(screen_width - int(rect_.width), 0)));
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
    if (kind == press_kind::tab_market
        && CheckCollisionPointRec(mouse, l.tab_market)) {
        tab_ = tab::market;
        selected_ = 0;
        scroll_ = 0;
        return result;
    }
    if (kind == press_kind::tab_refinery
        && CheckCollisionPointRec(mouse, l.tab_refinery)) {
        tab_ = tab::refinery;
        selected_ = 0;
        scroll_ = 0;
        return result;
    }
    if (kind == press_kind::tab_industry
        && CheckCollisionPointRec(mouse, l.tab_industry)) {
        tab_ = tab::industry;
        selected_ = 0;
        scroll_ = 0;
        return result;
    }
    if (kind == press_kind::row
        && row_at(l, mouse, row_count) == index) {
        selected_ = index;
        return result;
    }
    if (kind != press_kind::action || index < 0
        || index >= l.action_count
        || !CheckCollisionPointRec(mouse, l.actions[index])) {
        return result;
    }

    if (tab_ == tab::market) {
        const item_def* item = &item_catalog()[selected_];
        result.item_id = item->id;
        if (index == 0 || index == 1) {
            result.action = market_window_action::buy;
            result.quantity = index == 0 ? 1 : 10;
        } else {
            result.action = market_window_action::sell;
            result.quantity = index == 2
                ? 1
                : storage.cargo_count(station, item->id);
        }
        if (result.action == market_window_action::sell
            && result.quantity <= 0) {
            result = {};
        }
        return result;
    }

    if (tab_ == tab::industry) {
        const blueprint_recipe* recipe =
            &blueprint_recipes()[selected_];
        if (index == 0) {
            if (manufacturing_can_start(
                    manufacturing, storage, station,
                    recipe->blueprint_id)) {
                result.action = market_window_action::manufacture_start;
                result.item_id = recipe->blueprint_id;
            }
        } else if (manufacturing_ready(manufacturing, station)) {
            result.action = market_window_action::manufacture_claim;
            result.item_id = manufacturing.job.output_id;
        }
        return result;
    }

    const refinery_recipe* recipe = &refinery_recipes()[selected_];
    if (refinery_batches(storage, station, recipe->ore_id) > 0) {
        result.action = market_window_action::refine;
        result.item_id = recipe->ore_id;
    }
    (void)aurels;
    return result;
}

void market_window::draw(const station_storage& storage,
                         const manufacturing_state& manufacturing,
                         scene_id station, int aurels,
                         const Rectangle& avoid) const {
    if (!visible_) {
        return;
    }

    const float s = ui_metrics_current().hud_scale;
    (void)avoid;
    const layout l = layout_for(rect_);
    const int x = int(l.panel.x);
    const int y = int(l.panel.y);
    const int width = int(l.panel.width);
    const int height = int(l.panel.height);
    const Vector2 mouse = GetMousePosition();

    const int title_font = ui_scaled(18, s, 12);
    const int subtitle_font = ui_scaled(10, s, 8);
    const int tab_font = ui_scaled(11, s, 8);
    const int column_font = ui_scaled(10, s, 8);
    const int row_font = ui_scaled(12, s, 9);
    const int small_font = ui_scaled(10, s, 8);
    const int button_font = ui_scaled(12, s, 9);

    DrawRectangle(x + 3, y + 3, width, height, kShadow);
    DrawRectangleRec(l.panel, kBackground);
    DrawRectangle(x, y, width, l.header_height, kHeaderFill);
    DrawRectangleLinesEx(l.panel, 1.0f, kBorder);
    DrawRectangle(x, y + l.header_height - 1, width, 1, kDivider);

    DrawText("STATION MARKET", x + l.padding, y + ui_scaled(10, s),
             title_font, kTextBright);
    char subtitle[64];
    snprintf(subtitle, sizeof(subtitle), "AURELS %d", aurels);
    DrawText(subtitle, x + l.padding, y + ui_scaled(34, s),
             subtitle_font, kAccentMuted);

    draw_close_button(l.close, CheckCollisionPointRec(mouse, l.close));

    draw_button(l.tab_market, "MARKET", true,
                tab_ == tab::market
                    || CheckCollisionPointRec(mouse, l.tab_market),
                tab_font);
    draw_button(l.tab_refinery, "REFINERY", true,
                tab_ == tab::refinery
                    || CheckCollisionPointRec(mouse, l.tab_refinery),
                tab_font);
    draw_button(l.tab_industry, "INDUSTRY", true,
                tab_ == tab::industry
                    || CheckCollisionPointRec(mouse, l.tab_industry),
                tab_font);
    const Rectangle active_tab = tab_ == tab::market ? l.tab_market
        : tab_ == tab::refinery ? l.tab_refinery : l.tab_industry;
    DrawRectangle(int(active_tab.x),
                  int(active_tab.y + active_tab.height) - 2,
                  int(active_tab.width), 2, kAccent);

    const int column_y = l.tabs_top + l.tabs_height
        + (l.column_header_height - column_font) / 2;
    DrawText("ITEM", l.item_left, column_y, column_font, kMuted);
    const int bp_right = l.owned_right;
    const int time_right = bp_right - ui_scaled(44, s, 26);
    const int cp_right = time_right - ui_scaled(42, s, 24);
    const int ti_right = cp_right - ui_scaled(38, s, 22);
    const int fe_right = ti_right - ui_scaled(38, s, 22);
    if (tab_ == tab::industry) {
        draw_right("FE", fe_right, column_y, column_font, kMuted);
        draw_right("TI", ti_right, column_y, column_font, kMuted);
        draw_right("CP", cp_right, column_y, column_font, kMuted);
        draw_right("TIME", time_right, column_y, column_font, kMuted);
        draw_right("BP", bp_right, column_y, column_font, kMuted);
    } else {
        draw_right("TYPE", l.type_right, column_y, column_font, kMuted);
        draw_right("BUY", l.buy_right, column_y, column_font, kMuted);
        draw_right("SELL", l.sell_right, column_y, column_font, kMuted);
        draw_right("OWN", l.owned_right, column_y, column_font, kMuted);
    }

    const int row_count = tab_ == tab::market
        ? item_catalog_size()
        : tab_ == tab::refinery ? refinery_recipe_count()
                                : blueprint_recipe_count();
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
        const int text_y = row_y + (l.row_height - row_font) / 2;

        if (tab_ == tab::market) {
            const item_def* item = &item_catalog()[index];
            const int owned = storage.cargo_count(station, item->id);
            char buy[24];
            char sell[24];
            char own[24];
            snprintf(buy, sizeof(buy), "%d", item->buy_price);
            snprintf(sell, sizeof(sell), "%d", item->sell_price);
            snprintf(own, sizeof(own), "x%d", owned);
            DrawText(item->name, l.item_left, text_y, row_font,
                     selected ? WHITE : kTextBright);
            draw_right(item_kind_label(item->kind), l.type_right, text_y,
                       small_font, kMuted);
            draw_right(buy, l.buy_right, text_y, row_font, kText);
            draw_right(sell, l.sell_right, text_y, row_font, kText);
            draw_right(own, l.owned_right, text_y, row_font,
                       owned > 0 ? kText : kMuted);
        } else if (tab_ == tab::refinery) {
            const refinery_recipe& recipe = refinery_recipes()[index];
            const item_def* ore = find_item(recipe.ore_id);
            const item_def* output = find_item(recipe.output_id);
            const int owned = storage.cargo_count(station, recipe.ore_id);
            const int batches = refinery_batches(storage, station, recipe.ore_id);
            char name[96];
            snprintf(name, sizeof(name), "%s -> %s",
                     ore ? ore->name : recipe.ore_id,
                     output ? output->name : recipe.output_id);
            char ratio[24];
            char own[24];
            char batch_text[24];
            snprintf(ratio, sizeof(ratio), "%d : 1", recipe.ore_per_ingot);
            snprintf(own, sizeof(own), "x%d", owned);
            snprintf(batch_text, sizeof(batch_text), "%d", batches);
            DrawText(name, l.item_left, text_y, row_font,
                     selected ? WHITE : kTextBright);
            draw_right(ratio, l.type_right, text_y, small_font, kMuted);
            draw_right(own, l.sell_right, text_y, row_font,
                       owned > 0 ? kText : kMuted);
            draw_right(batch_text, l.owned_right, text_y, row_font,
                       batches > 0 ? kText : kMuted);
        } else {
            const blueprint_recipe& recipe = blueprint_recipes()[index];
            const int blueprints =
                storage.cargo_count(station, recipe.blueprint_id);
            char iron[24];
            char titanium[24];
            char components[24];
            char duration[24];
            char owned_bp[24];
            snprintf(iron, sizeof(iron), "%d", recipe.iron_ingots);
            snprintf(titanium, sizeof(titanium), "%d", recipe.titanium_ingots);
            snprintf(components, sizeof(components), "%d",
                     recipe.damaged_components);
            snprintf(duration, sizeof(duration), "%ds",
                     int(recipe.seconds));
            snprintf(owned_bp, sizeof(owned_bp), "x%d", blueprints);
            DrawText(output_name_for(recipe.output_id),
                     l.item_left, text_y, row_font,
                     selected ? WHITE : kTextBright);
            draw_right(iron, fe_right, text_y, row_font, kText);
            draw_right(titanium, ti_right, text_y, row_font, kText);
            draw_right(components, cp_right, text_y, row_font,
                       recipe.damaged_components > 0 ? kText : kMuted);
            draw_right(duration, time_right, text_y, row_font, kText);
            draw_right(owned_bp, bp_right, text_y, row_font,
                       blueprints > 0 ? kText : kMuted);
        }
    }

    if (row_count > l.rows_visible && l.rows_visible > 0) {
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

    if (tab_ == tab::industry) {
        const int status_y = l.rows_bottom + ui_scaled(4, s, 2);
        char status[128];
        Color status_color = kMuted;
        if (!manufacturing.job.active) {
            snprintf(status, sizeof(status), "NO ACTIVE JOB");
        } else if (manufacturing.job.station != station) {
            snprintf(status, sizeof(status), "INDUSTRY BUSY AT ANOTHER STATION");
        } else {
            const char* name = output_name_for(manufacturing.job.output_id);
            if (manufacturing_ready(manufacturing, station)) {
                snprintf(status, sizeof(status), "%s  READY - CLAIM", name);
                status_color = kAccent;
            } else {
                snprintf(status, sizeof(status), "%s  %.1f / %.1fs",
                         name, manufacturing.job.elapsed,
                         manufacturing.job.duration);
            }
        }
        DrawText(status, l.item_left, status_y, small_font, status_color);
    }

    if (tab_ == tab::market) {
        const item_def* item = row_count > 0
            ? &item_catalog()[selected_]
            : nullptr;
        const int owned = item
            ? storage.cargo_count(station, item->id)
            : 0;
        const int buy_price = item ? item->buy_price : 0;
        const bool can_buy1 = item && aurels >= buy_price;
        const bool can_buy10 = item && aurels >= buy_price * 10;
        const bool can_sell1 = item && owned >= 1;
        const bool can_sell_all = item && owned > 0;
        draw_button(l.actions[0], "BUY 1", can_buy1,
                    CheckCollisionPointRec(mouse, l.actions[0]), button_font);
        draw_button(l.actions[1], "BUY 10", can_buy10,
                    CheckCollisionPointRec(mouse, l.actions[1]), button_font);
        draw_button(l.actions[2], "SELL 1", can_sell1,
                    CheckCollisionPointRec(mouse, l.actions[2]), button_font);
        draw_button(l.actions[3], "SELL ALL", can_sell_all,
                    CheckCollisionPointRec(mouse, l.actions[3]), button_font);
    } else if (tab_ == tab::refinery) {
        const refinery_recipe* recipe = row_count > 0
            ? &refinery_recipes()[selected_]
            : nullptr;
        const int batches = recipe
            ? refinery_batches(storage, station, recipe->ore_id)
            : 0;
        draw_button(l.actions[0], "REFINE ALL", batches > 0,
                    CheckCollisionPointRec(mouse, l.actions[0]), button_font);
    } else {
        const blueprint_recipe* recipe = row_count > 0
            ? &blueprint_recipes()[selected_]
            : nullptr;
        const bool can_start = recipe
            && manufacturing_can_start(manufacturing, storage, station,
                                       recipe->blueprint_id);
        const bool can_claim = manufacturing_ready(manufacturing, station);
        draw_button(l.actions[0], "START", can_start,
                    CheckCollisionPointRec(mouse, l.actions[0]), button_font);
        draw_button(l.actions[1], "CLAIM", can_claim,
                    CheckCollisionPointRec(mouse, l.actions[1]), button_font);
    }
}
