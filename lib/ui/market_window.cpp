#include "ui/market_window.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "economy/contracts.hpp"
#include "economy/economy.hpp"
#include "economy/market.hpp"
#include "scenes/system_layout.hpp"
#include "ship/ship_class.hpp"
#include "ship/station_storage.hpp"
#include "ui/close_button.hpp"
#include "ui/ui_metrics.hpp"

namespace {

constexpr float kPanelWidth = 660.0f;
constexpr float kPanelHeight = 560.0f;
constexpr float kMargin = 24.0f;
constexpr float kPanelGap = 16.0f;
constexpr float kPadding = 14.0f;
constexpr float kHeaderHeight = 58.0f;
constexpr float kTabsHeight = 30.0f;
constexpr float kColumnHeaderHeight = 18.0f;
constexpr float kRowHeight = 22.0f;
constexpr float kContractRowHeight = 38.0f;
constexpr float kActionHeight = 36.0f;
constexpr float kInputHeight = 28.0f;

const Color kBackground { 10, 14, 20, 230 };
const Color kHeaderFill { 0, 221, 255, 28 };
const Color kBorder { 0, 221, 255, 110 };
const Color kDivider { 0, 221, 255, 70 };
const Color kAccent { 0, 221, 255, 255 };
const Color kAccentMuted { 0, 221, 255, 200 };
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
const Color kTrack { 26, 32, 42, 210 };
const Color kThumb { 0, 221, 255, 140 };
const Color kShadow { 0, 0, 0, 110 };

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

int parse_positive(const std::string& text) {
    if (text.empty()) {
        return 0;
    }
    long value = 0;
    for (char c : text) {
        if (c < '0' || c > '9') {
            continue;
        }
        value = value * 10 + (c - '0');
        if (value > 999999999L) {
            value = 999999999L;
            break;
        }
    }
    return static_cast<int>(value);
}

void format_duration(double seconds, char* out, size_t size) {
    if (seconds < 0.0) {
        seconds = 0.0;
    }
    const int total = static_cast<int>(seconds);
    const int days = total / 86400;
    const int hours = (total % 86400) / 3600;
    const int minutes = (total % 3600) / 60;
    const int secs = total % 60;
    if (days > 0) {
        snprintf(out, size, "%dd %dh", days, hours);
    } else if (hours > 0) {
        snprintf(out, size, "%dh %dm", hours, minutes);
    } else if (minutes > 0) {
        snprintf(out, size, "%dm %ds", minutes, secs);
    } else {
        snprintf(out, size, "%ds", secs);
    }
}

std::vector<int> visible_contract_indices(const contract_state& contracts,
                                          scene_id station) {
    std::vector<int> rows;
    const int count = contract_definition_count();
    for (int i = 0; i < count; i++) {
        if (contract_visible_at(contracts, station, i)) {
            rows.push_back(i);
        }
    }
    return rows;
}

void draw_input_box(const Rectangle& rect, const std::string& text,
                    bool focused, int font_size) {
    const float s = ui_metrics_current().hud_scale;
    DrawRectangleRec(rect, kButton);
    DrawRectangleLinesEx(rect, 1.0f, focused ? kAccent : kBorder);
    const int inset = ui_scaled(6, s, 3);
    const int text_y = int(rect.y + (rect.height - font_size) * 0.5f);
    const char* shown = text.empty() ? "0" : text.c_str();
    DrawText(shown, int(rect.x) + inset, text_y, font_size,
             text.empty() ? kMuted : kTextBright);
    if (focused && (int(GetTime() * 2.0) % 2) == 0) {
        const int text_w = text.empty() ? 0 : MeasureText(text.c_str(),
                                                          font_size);
        DrawRectangle(int(rect.x) + inset + text_w,
                      int(rect.y) + ui_scaled(4, s, 2), 1,
                      int(rect.height) - ui_scaled(8, s, 4), kAccent);
    }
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
    focused_ = input_field::none;
    price_text_ = "0";
    quantity_text_ = "1";
    replace_on_type_ = false;
    prefill_price_ = true;
    rect_ = compute_layout(avoid).panel;
}

void market_window::close() {
    visible_ = false;
    dragging_ = false;
    pressed_kind_ = press_kind::none;
    pressed_index_ = -1;
    focused_ = input_field::none;
    replace_on_type_ = false;
    rect_ = {};
}

bool market_window::captures_pointer() const {
    if (!visible_) {
        return false;
    }
    return CheckCollisionPointRec(GetMousePosition(), rect_);
}

bool market_window::on_escape() {
    if (!visible_ || focused_ == input_field::none) {
        return false;
    }
    focused_ = input_field::none;
    replace_on_type_ = false;
    return true;
}

market_window::layout market_window::compute_layout(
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
        float(ui_scaled(int(kPanelHeight), s)), screen_height - 2.0f * margin),
        float(ui_scaled(180, s)));

    return layout_for({
        left, (screen_height - height) * 0.5f, width, height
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
    l.row_height = ui_scaled(
        int(tab_ == tab::contracts ? kContractRowHeight : kRowHeight),
        s, 13);

    l.close = close_button_rect(l.panel);

    const float tab_gap = float(ui_scaled(6, s, 3));
    constexpr int kTabCount = 5;
    const float tab_width = (l.panel.width - 2.0f * l.padding
                             - tab_gap * float(kTabCount - 1))
        / float(kTabCount);
    l.tabs_top = int(l.panel.y) + l.header_height
        + ui_scaled(int(kPadding), s) / 2;
    const float tab_x = l.panel.x + l.padding;
    const auto tab_rect = [&](int index) {
        return Rectangle {
            tab_x + float(index) * (tab_width + tab_gap),
            float(l.tabs_top),
            tab_width,
            float(l.tabs_height)
        };
    };
    l.tab_market = tab_rect(0);
    l.tab_orders = tab_rect(1);
    l.tab_contracts = tab_rect(2);
    l.tab_refinery = tab_rect(3);
    l.tab_industry = tab_rect(4);

    const int action_top = int(l.panel.y + l.panel.height) - l.padding
        - ui_scaled(int(kActionHeight), s, 22);
    l.action_count = tab_ == tab::market ? 4
        : tab_ == tab::contracts ? 2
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

    l.input_height = ui_scaled(int(kInputHeight), s, 18);
    l.input_top = action_top - ui_scaled(6, s, 3) - l.input_height;
    const int label_width = ui_scaled(48, s, 34);
    const int box_width = ui_scaled(96, s, 64);
    const int x0 = int(l.panel.x) + l.padding;
    l.price_label_x = x0;
    l.price_box = {
        float(x0 + label_width), float(l.input_top),
        float(box_width), float(l.input_height)
    };
    l.qty_label_x = int(l.price_box.x + l.price_box.width)
        + ui_scaled(16, s, 8);
    l.qty_box = {
        float(l.qty_label_x + label_width), float(l.input_top),
        float(box_width), float(l.input_height)
    };
    const int max_width = ui_scaled(64, s, 42);
    const int max_gap = ui_scaled(4, s, 2);
    const float max_x = l.qty_box.x + l.qty_box.width
        + float(ui_scaled(8, s, 4));
    l.max_buy = {
        max_x, float(l.input_top), float(max_width), float(l.input_height)
    };
    l.max_sell = {
        max_x + float(max_width + max_gap), float(l.input_top),
        float(max_width), float(l.input_height)
    };

    l.rows_top = l.tabs_top + l.tabs_height + l.column_header_height
        + ui_scaled(4, s);
    int rows_bottom = action_top - ui_scaled(8, s);
    if (tab_ == tab::market) {
        rows_bottom = l.input_top - ui_scaled(8, s);
    } else if (tab_ == tab::industry) {
        rows_bottom = action_top - ui_scaled(8, s) - ui_scaled(20, s, 12);
    }
    l.rows_bottom = rows_bottom;
    l.rows_visible = std::max(
        (l.rows_bottom - l.rows_top) / l.row_height, 0);

    const int content_right = int(l.panel.x + l.panel.width) - l.padding;
    l.content_right = content_right;
    l.status_right = content_right - ui_scaled(2, s);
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
                                           const market_state& market,
                                           const contract_state& contracts,
                                           const reputation_state& reputation,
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
    const float min_x = float(ui_window_left_limit());
    const float max_x = std::max(
        float(screen_width - int(rect_.width)), min_x);
    rect_.x = std::clamp(rect_.x, min_x, max_x);
    rect_.y = std::clamp(
        rect_.y, 0.0f,
        float(std::max(screen_height - int(rect_.height), 0)));
    layout l = layout_for(rect_);
    const Vector2 mouse = GetMousePosition();

    const std::vector<const market_order*> player_orders =
        market_player_orders(market, station);
    const std::vector<int> contract_rows =
        visible_contract_indices(contracts, station);
    int row_count = 0;
    switch (tab_) {
    case tab::market: row_count = item_catalog_size(); break;
    case tab::orders: row_count = static_cast<int>(player_orders.size()); break;
    case tab::contracts:
        row_count = static_cast<int>(contract_rows.size());
        break;
    case tab::refinery: row_count = refinery_recipe_count(); break;
    case tab::industry: row_count = blueprint_recipe_count(); break;
    }
    if (row_count > 0) {
        selected_ = std::clamp(selected_, 0, row_count - 1);
    } else {
        selected_ = 0;
    }
    const int max_scroll = std::max(row_count - l.rows_visible, 0);

    if (prefill_price_ && tab_ == tab::market && row_count > 0) {
        const item_def* item = &item_catalog()[selected_];
        const market_quote quote = market_quote_for(market, station, item->id);
        price_text_ = std::to_string(
            quote.ask_price > 0 ? quote.ask_price : item->buy_price);
        quantity_text_ = "1";
        prefill_price_ = false;
    }

    if (focused_ != input_field::none) {
        std::string& text = focused_ == input_field::price
            ? price_text_ : quantity_text_;
        if (IsKeyPressed(KEY_BACKSPACE)) {
            if (!text.empty()) {
                text.pop_back();
            }
            replace_on_type_ = false;
        }
        int ch = 0;
        while ((ch = GetCharPressed()) > 0) {
            if (ch >= '0' && ch <= '9' && text.size() < 9) {
                if (replace_on_type_) {
                    text.clear();
                    replace_on_type_ = false;
                }
                text.push_back(static_cast<char>(ch));
            }
        }
        if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) {
            focused_ = input_field::none;
            replace_on_type_ = false;
        }
    }

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        pressed_kind_ = press_kind::none;
        pressed_index_ = -1;
        const bool on_price = tab_ == tab::market
            && CheckCollisionPointRec(mouse, l.price_box);
        const bool on_qty = tab_ == tab::market
            && CheckCollisionPointRec(mouse, l.qty_box);
        if (on_price) {
            focused_ = input_field::price;
            replace_on_type_ = true;
        } else if (on_qty) {
            focused_ = input_field::quantity;
            replace_on_type_ = true;
        } else {
            focused_ = input_field::none;
            replace_on_type_ = false;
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
            } else if (CheckCollisionPointRec(mouse, l.tab_orders)) {
                pressed_kind_ = press_kind::tab_orders;
            } else if (CheckCollisionPointRec(mouse, l.tab_contracts)) {
                pressed_kind_ = press_kind::tab_contracts;
            } else if (CheckCollisionPointRec(mouse, l.tab_refinery)) {
                pressed_kind_ = press_kind::tab_refinery;
            } else if (CheckCollisionPointRec(mouse, l.tab_industry)) {
                pressed_kind_ = press_kind::tab_industry;
            } else if (tab_ == tab::market
                       && CheckCollisionPointRec(mouse, l.max_buy)) {
                pressed_kind_ = press_kind::qty_max;
                pressed_index_ = 0;
            } else if (tab_ == tab::market
                       && CheckCollisionPointRec(mouse, l.max_sell)) {
                pressed_kind_ = press_kind::qty_max;
                pressed_index_ = 1;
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
    if (kind == press_kind::tab_market
        && CheckCollisionPointRec(mouse, l.tab_market)) {
        tab_ = tab::market;
        selected_ = 0;
        scroll_ = 0;
        prefill_price_ = true;
        return result;
    }
    if (kind == press_kind::tab_orders
        && CheckCollisionPointRec(mouse, l.tab_orders)) {
        tab_ = tab::orders;
        selected_ = 0;
        scroll_ = 0;
        return result;
    }
    if (kind == press_kind::tab_contracts
        && CheckCollisionPointRec(mouse, l.tab_contracts)) {
        tab_ = tab::contracts;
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
        if (tab_ == tab::market) {
            prefill_price_ = true;
        }
        return result;
    }
    if (kind == press_kind::qty_max && index >= 0 && index < 2) {
        const Rectangle target = index == 0 ? l.max_buy : l.max_sell;
        if (!CheckCollisionPointRec(mouse, target)) {
            return result;
        }
        const int item_count = item_catalog_size();
        if (item_count <= 0) {
            return result;
        }
        const item_def* item =
            &item_catalog()[std::clamp(selected_, 0, item_count - 1)];
        const market_quote quote =
            market_quote_for(market, station, item->id);
        int max_quantity = 0;
        if (index == 0) {
            if (quote.ask_price > 0) {
                price_text_ = std::to_string(quote.ask_price);
                max_quantity = std::min(
                    quote.ask_quantity, aurels / quote.ask_price);
            }
        } else if (quote.bid_price > 0) {
            price_text_ = std::to_string(quote.bid_price);
            max_quantity = std::min(
                quote.bid_quantity,
                storage.cargo_count(station, item->id));
        }
        if (max_quantity > 0) {
            quantity_text_ = std::to_string(max_quantity);
            replace_on_type_ = false;
        }
        return result;
    }
    if (kind != press_kind::action || index < 0
        || index >= l.action_count
        || !CheckCollisionPointRec(mouse, l.actions[index])) {
        return result;
    }

    if (tab_ == tab::market) {
        const int item_count = item_catalog_size();
        if (item_count <= 0) {
            return result;
        }
        const item_def* item =
            &item_catalog()[std::clamp(selected_, 0, item_count - 1)];
        const int price = parse_positive(price_text_);
        const int quantity = parse_positive(quantity_text_);
        if (index < 2) {
            const order_side side = index == 0
                ? order_side::buy : order_side::sell;
            if (!market_can_trade_now(market, storage, aurels, station,
                                      item->id, side, quantity, reputation)) {
                return result;
            }
            result.action = market_window_action::trade_now;
            result.item_id = item->id;
            result.quantity = quantity;
            result.side = side;
            return result;
        }
        const order_side side = index == 2
            ? order_side::buy : order_side::sell;
        if (!market_can_place(market, storage, aurels, station, item->id,
                              side, price, quantity, reputation)) {
            return result;
        }
        result.action = market_window_action::place_order;
        result.item_id = item->id;
        result.quantity = quantity;
        result.price = price;
        result.side = side;
        return result;
    }

    if (tab_ == tab::orders) {
        if (index == 0 && !player_orders.empty()) {
            const market_order* order = player_orders[std::clamp(
                selected_, 0, static_cast<int>(player_orders.size()) - 1)];
            result.action = market_window_action::cancel_order;
            result.order_id = order->id;
        }
        return result;
    }

    if (tab_ == tab::contracts) {
        if (contract_rows.empty()) {
            return result;
        }
        const int contract_index = contract_rows[std::clamp(
            selected_, 0, static_cast<int>(contract_rows.size()) - 1)];
        if (index == 0) {
            if (contract_can_accept(contracts, storage, aurels, reputation,
                                    station, contract_index)) {
                result.action = market_window_action::contract_accept;
                result.contract_index = contract_index;
            }
        } else if (index == 1) {
            if (contract_can_complete(contracts, storage, reputation, station,
                                      contract_index)) {
                result.action = market_window_action::contract_complete;
                result.contract_index = contract_index;
            }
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
    return result;
}

void market_window::draw(const station_storage& storage,
                         const manufacturing_state& manufacturing,
                         const market_state& market,
                         const contract_state& contracts,
                         const reputation_state& reputation,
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
    const int tab_font = ui_scaled(10, s, 8);
    const int column_font = ui_scaled(10, s, 8);
    const int row_font = ui_scaled(12, s, 9);
    const int small_font = ui_scaled(10, s, 8);
    const int button_font = ui_scaled(12, s, 9);

    DrawRectangle(x + 3, y + 3, width, height, kShadow);
    DrawRectangleRec(l.panel, kBackground);
    DrawRectangle(x, y, width, l.header_height, kHeaderFill);
    DrawRectangleLinesEx(l.panel, 1.0f, kBorder);
    DrawRectangle(x, y + l.header_height - 1, width, 1, kDivider);

    DrawText("STATION EXCHANGE", x + l.padding, y + ui_scaled(10, s),
             title_font, kTextBright);
    const int broker_permille =
        reputation_broker_fee_permille(reputation, station);
    const int tax_permille =
        reputation_sales_tax_permille(reputation, station);
    char subtitle[96];
    snprintf(subtitle, sizeof(subtitle),
             "AURELS %d   BROKER %.1f%%   TAX %.1f%%",
             aurels, broker_permille / 10.0, tax_permille / 10.0);
    DrawText(subtitle, x + l.padding, y + ui_scaled(34, s),
             subtitle_font, kAccentMuted);
    if (reputation_refuses_service(reputation,
                                   faction_for_station(station))) {
        draw_right("TRADE DENIED - STANDING TOO LOW",
                   int(l.panel.x + l.panel.width) - l.padding,
                   y + ui_scaled(34, s), subtitle_font,
                   Color { 255, 106, 90, 255 });
    }

    draw_close_button(l.close, CheckCollisionPointRec(mouse, l.close));

    const Rectangle tabs[5] = {
        l.tab_market, l.tab_orders, l.tab_contracts,
        l.tab_refinery, l.tab_industry
    };
    const char* tab_labels[5] = {
        "MARKET", "ORDERS", "CONTRACTS", "REFINERY", "INDUSTRY"
    };
    const int active_index = static_cast<int>(tab_);
    for (int i = 0; i < 5; i++) {
        draw_button(tabs[i], tab_labels[i], true,
                    i == active_index
                        || CheckCollisionPointRec(mouse, tabs[i]),
                    tab_font);
    }
    const Rectangle active_tab = tabs[active_index];
    DrawRectangle(int(active_tab.x),
                  int(active_tab.y + active_tab.height) - 2,
                  int(active_tab.width), 2, kAccent);

    const std::vector<const market_order*> player_orders =
        market_player_orders(market, station);
    const std::vector<int> contract_rows =
        visible_contract_indices(contracts, station);
    int row_count = 0;
    switch (tab_) {
    case tab::market: row_count = item_catalog_size(); break;
    case tab::orders: row_count = static_cast<int>(player_orders.size()); break;
    case tab::contracts:
        row_count = static_cast<int>(contract_rows.size());
        break;
    case tab::refinery: row_count = refinery_recipe_count(); break;
    case tab::industry: row_count = blueprint_recipe_count(); break;
    }

    const int column_y = l.tabs_top + l.tabs_height
        + (l.column_header_height - column_font) / 2;
    const int bp_right = l.owned_right;
    const int time_right = bp_right - ui_scaled(44, s, 26);
    const int cp_right = time_right - ui_scaled(42, s, 24);
    const int ti_right = cp_right - ui_scaled(38, s, 22);
    const int fe_right = ti_right - ui_scaled(38, s, 22);
    if (tab_ == tab::industry) {
        DrawText("ITEM", l.item_left, column_y, column_font, kMuted);
        draw_right("FE", fe_right, column_y, column_font, kMuted);
        draw_right("TI", ti_right, column_y, column_font, kMuted);
        draw_right("CP", cp_right, column_y, column_font, kMuted);
        draw_right("TIME", time_right, column_y, column_font, kMuted);
        draw_right("BP", bp_right, column_y, column_font, kMuted);
    } else if (tab_ == tab::contracts) {
        DrawText("CONTRACT", l.item_left, column_y, column_font, kMuted);
        draw_right("STATUS", l.status_right, column_y, column_font, kMuted);
    } else if (tab_ == tab::orders) {
        DrawText("ITEM", l.item_left, column_y, column_font, kMuted);
        draw_right("SIDE", l.type_right, column_y, column_font, kMuted);
        draw_right("PRICE", l.buy_right, column_y, column_font, kMuted);
        draw_right("QTY", l.sell_right, column_y, column_font, kMuted);
        draw_right("TIME", l.owned_right, column_y, column_font, kMuted);
    } else if (tab_ == tab::market) {
        DrawText("ITEM", l.item_left, column_y, column_font, kMuted);
        draw_right("TYPE", l.type_right, column_y, column_font, kMuted);
        draw_right("BID", l.buy_right, column_y, column_font, kMuted);
        draw_right("ASK", l.sell_right, column_y, column_font, kMuted);
        draw_right("OWN", l.owned_right, column_y, column_font, kMuted);
    } else {
        DrawText("ITEM", l.item_left, column_y, column_font, kMuted);
        draw_right("TYPE", l.type_right, column_y, column_font, kMuted);
        draw_right("OWN", l.sell_right, column_y, column_font, kMuted);
        draw_right("BATCH", l.owned_right, column_y, column_font, kMuted);
    }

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

        if (tab_ == tab::contracts) {
            const int contract_index = contract_rows[index];
            const contract_def& def =
                contract_definitions()[contract_index];
            const contract_entry& entry =
                contract_entry_for(contracts, contract_index);
            const item_def* item = find_item(def.item_id);
            const char* item_name = item ? item->name : def.item_id;
            const int line1_y = row_y + ui_scaled(4, s, 2);
            const int line2_y = row_y + l.row_height - small_font
                - ui_scaled(4, s, 2);
            DrawText(def.title, l.item_left, line1_y, row_font,
                     selected ? WHITE : kTextBright);
            char status[48];
            Color status_color = kText;
            if (entry.status == contract_status::available) {
                if (!contract_unlocked(def, reputation)) {
                    snprintf(status, sizeof(status), "LOCKED");
                    status_color = Color { 255, 190, 90, 255 };
                } else {
                    snprintf(status, sizeof(status), "AVAILABLE");
                    status_color = kAccent;
                }
            } else if (entry.status == contract_status::active) {
                if (def.destination == station) {
                    snprintf(status, sizeof(status), "DELIVER");
                    status_color = kReady;
                } else {
                    char remaining[32];
                    format_duration(entry.remaining, remaining,
                                    sizeof(remaining));
                    snprintf(status, sizeof(status), "IN TRANSIT %s",
                             remaining);
                    status_color = kAccentMuted;
                }
            } else {
                char remaining[32];
                format_duration(entry.remaining, remaining,
                                sizeof(remaining));
                snprintf(status, sizeof(status), "RESTOCK %s", remaining);
                status_color = kMuted;
            }
            draw_right(status, l.status_right, line1_y, small_font,
                       status_color);

            char details[192];
            if (def.kind == contract_kind::item_exchange) {
                if (def.price > 0) {
                    snprintf(details, sizeof(details),
                             "BUY x%d %s FOR %d AURELS",
                             def.item_count, item_name, def.price);
                } else {
                    snprintf(details, sizeof(details),
                             "SELL x%d %s FOR %d AURELS",
                             def.item_count, item_name, -def.price);
                }
            } else {
                snprintf(details, sizeof(details),
                         "HAUL x%d %s TO %s  REWARD %d  COLLATERAL %d",
                         def.item_count, item_name,
                         site_label(def.destination), def.reward,
                         def.collateral);
            }
            int details_max_width = l.status_right - l.item_left;
            if (def.min_standing > 0) {
                char req[64];
                snprintf(req, sizeof(req), "REQ %s %.1f",
                         faction_short_name(faction_for_station(def.station)),
                         def.min_standing / 10.0);
                const int req_width = MeasureText(req, small_font);
                draw_right(req, l.status_right, line2_y, small_font,
                           Color { 255, 190, 90, 255 });
                details_max_width -= req_width + ui_scaled(12, s, 6);
            }
            draw_fit_text(details, l.item_left, line2_y,
                          std::max(details_max_width, 1), small_font, 8,
                          kMuted);
            continue;
        }

        const int text_y = row_y + (l.row_height - row_font) / 2;

        if (tab_ == tab::market) {
            const item_def* item = &item_catalog()[index];
            const market_quote quote =
                market_quote_for(market, station, item->id);
            const int owned = storage.cargo_count(station, item->id);
            char bid[24];
            char ask[24];
            char own[24];
            if (quote.bid_price > 0) {
                snprintf(bid, sizeof(bid), "%d", quote.bid_price);
            } else {
                snprintf(bid, sizeof(bid), "-");
            }
            if (quote.ask_price > 0) {
                snprintf(ask, sizeof(ask), "%d", quote.ask_price);
            } else {
                snprintf(ask, sizeof(ask), "-");
            }
            snprintf(own, sizeof(own), "x%d", owned);
            DrawText(item->name, l.item_left, text_y, row_font,
                     selected ? WHITE : kTextBright);
            draw_right(item_kind_label(item->kind), l.type_right, text_y,
                       small_font, kMuted);
            draw_right(bid, l.buy_right, text_y, row_font, kText);
            draw_right(ask, l.sell_right, text_y, row_font, kText);
            draw_right(own, l.owned_right, text_y, row_font,
                       owned > 0 ? kText : kMuted);
        } else if (tab_ == tab::orders) {
            const market_order* order = player_orders[index];
            const item_def* item = find_item(order->item_id.c_str());
            const char* name = item ? item->name : order->item_id.c_str();
            char price[24];
            char qty[24];
            char time[32];
            snprintf(price, sizeof(price), "%d", order->price);
            snprintf(qty, sizeof(qty), "x%d", order->quantity);
            format_duration(order->expires_at - market.clock, time,
                            sizeof(time));
            DrawText(name, l.item_left, text_y, row_font,
                     selected ? WHITE : kTextBright);
            draw_right(order->side == order_side::buy ? "BUY" : "SELL",
                       l.type_right, text_y, small_font,
                       order->side == order_side::buy ? kAccent : kReady);
            draw_right(price, l.buy_right, text_y, row_font, kText);
            draw_right(qty, l.sell_right, text_y, row_font, kText);
            draw_right(time, l.owned_right, text_y, small_font, kMuted);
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
        const int item_count = item_catalog_size();
        const item_def* item = item_count > 0
            ? &item_catalog()[std::clamp(selected_, 0, item_count - 1)]
            : nullptr;
        const int price = parse_positive(price_text_);
        const int quantity = parse_positive(quantity_text_);
        const int label_y = l.input_top
            + (l.input_height - small_font) / 2;
        DrawText("PRICE", l.price_label_x, label_y, small_font, kMuted);
        DrawText("QTY", l.qty_label_x, label_y, small_font, kMuted);
        draw_input_box(l.price_box, price_text_,
                       focused_ == input_field::price, row_font);
        draw_input_box(l.qty_box, quantity_text_,
                       focused_ == input_field::quantity, row_font);
        int max_buy_quantity = 0;
        int max_sell_quantity = 0;
        if (item) {
            const market_quote quote =
                market_quote_for(market, station, item->id);
            if (quote.ask_price > 0) {
                max_buy_quantity = std::min(
                    quote.ask_quantity, aurels / quote.ask_price);
            }
            if (quote.bid_price > 0) {
                max_sell_quantity = std::min(
                    quote.bid_quantity,
                    storage.cargo_count(station, item->id));
            }
        }
        draw_button(l.max_buy, "MAX BUY", max_buy_quantity > 0,
                    CheckCollisionPointRec(mouse, l.max_buy), small_font);
        draw_button(l.max_sell, "MAX SELL", max_sell_quantity > 0,
                    CheckCollisionPointRec(mouse, l.max_sell), small_font);
        const bool can_buy_now = item
            && market_can_trade_now(market, storage, aurels, station,
                                    item->id, order_side::buy, quantity,
                                    reputation);
        const bool can_sell_now = item
            && market_can_trade_now(market, storage, aurels, station,
                                    item->id, order_side::sell, quantity,
                                    reputation);
        const bool can_buy_order = item
            && market_can_place(market, storage, aurels, station, item->id,
                                order_side::buy, price, quantity, reputation);
        const bool can_sell_order = item
            && market_can_place(market, storage, aurels, station, item->id,
                                order_side::sell, price, quantity, reputation);
        if (item) {
            const market_quote quote =
                market_quote_for(market, station, item->id);
            char hint[96];
            snprintf(hint, sizeof(hint), "ASK %d x%d   BID %d x%d",
                     quote.ask_price, quote.ask_quantity,
                     quote.bid_price, quote.bid_quantity);
            const int hint_width = MeasureText(hint, small_font);
            if (l.max_sell.x + l.max_sell.width + float(hint_width)
                    + float(ui_scaled(10, s, 6))
                < float(l.content_right)) {
                draw_right(hint, l.content_right, label_y, small_font, kMuted);
            }
        }
        draw_button(l.actions[0], "BUY", can_buy_now,
                    CheckCollisionPointRec(mouse, l.actions[0]), button_font);
        draw_button(l.actions[1], "SELL", can_sell_now,
                    CheckCollisionPointRec(mouse, l.actions[1]), button_font);
        draw_button(l.actions[2], "PLACE BUY", can_buy_order,
                    CheckCollisionPointRec(mouse, l.actions[2]), button_font);
        draw_button(l.actions[3], "PLACE SELL", can_sell_order,
                    CheckCollisionPointRec(mouse, l.actions[3]), button_font);
    } else if (tab_ == tab::orders) {
        const bool can_cancel = !player_orders.empty();
        draw_button(l.actions[0], "CANCEL ORDER", can_cancel,
                    CheckCollisionPointRec(mouse, l.actions[0]), button_font);
    } else if (tab_ == tab::contracts) {
        bool can_accept = false;
        bool can_complete = false;
        if (!contract_rows.empty()) {
            const int contract_index = contract_rows[std::clamp(
                selected_, 0, static_cast<int>(contract_rows.size()) - 1)];
            can_accept = contract_can_accept(
                contracts, storage, aurels, reputation, station,
                contract_index);
            can_complete = contract_can_complete(
                contracts, storage, reputation, station, contract_index);
        }
        draw_button(l.actions[0], "ACCEPT", can_accept,
                    CheckCollisionPointRec(mouse, l.actions[0]), button_font);
        draw_button(l.actions[1], "DELIVER", can_complete,
                    CheckCollisionPointRec(mouse, l.actions[1]), button_font);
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
