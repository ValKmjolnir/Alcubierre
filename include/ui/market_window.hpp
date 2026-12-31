#pragma once

#include <raylib.h>

#include <cstdint>
#include <string>

#include "economy/market.hpp"
#include "scenes/scene_id.hpp"
#include "ui/modal_stack.hpp"

class station_storage;
struct manufacturing_state;
struct contract_state;

enum class market_window_action {
    none,
    trade_now,
    place_order,
    cancel_order,
    refine,
    manufacture_start,
    manufacture_claim,
    contract_accept,
    contract_complete
};

struct market_window_result {
    market_window_action action = market_window_action::none;
    const char* item_id = nullptr;
    int quantity = 0;
    int price = 0;
    order_side side = order_side::buy;
    uint32_t order_id = 0;
    int contract_index = -1;
};

class market_window: public modal_layer {
public:
    void open(const Rectangle& avoid);
    void close();

    bool visible() const override { return visible_; }
    bool captures_pointer() const override;
    bool blocks_settings_input() const override { return false; }
    bool on_escape() override;
    bool typing() const { return focused_ != input_field::none; }

    market_window_result update(const station_storage& storage,
                                const manufacturing_state& manufacturing,
                                const market_state& market,
                                const contract_state& contracts,
                                const reputation_state& reputation,
                                scene_id station, int aurels,
                                const Rectangle& avoid);
    void draw(const station_storage& storage,
              const manufacturing_state& manufacturing,
              const market_state& market,
              const contract_state& contracts,
              const reputation_state& reputation,
              scene_id station, int aurels,
              const Rectangle& avoid) const;

private:
    enum class tab {
        market,
        orders,
        contracts,
        refinery,
        industry
    };

    enum class press_kind {
        none,
        close,
        tab_market,
        tab_orders,
        tab_contracts,
        tab_refinery,
        tab_industry,
        row,
        action,
        qty_max
    };

    enum class input_field {
        none,
        price,
        quantity
    };

    struct layout {
        Rectangle panel {};
        Rectangle close {};
        Rectangle tab_market {};
        Rectangle tab_orders {};
        Rectangle tab_contracts {};
        Rectangle tab_refinery {};
        Rectangle tab_industry {};
        Rectangle actions[4] {};
        int action_count = 0;
        Rectangle price_box {};
        Rectangle qty_box {};
        Rectangle max_buy {};
        Rectangle max_sell {};
        int price_label_x = 0;
        int qty_label_x = 0;
        int input_top = 0;
        int input_height = 0;
        int padding = 0;
        int header_height = 0;
        int tabs_top = 0;
        int tabs_height = 0;
        int column_header_height = 0;
        int rows_top = 0;
        int rows_bottom = 0;
        int row_height = 0;
        int rows_visible = 0;
        int content_right = 0;
        int owned_right = 0;
        int sell_right = 0;
        int buy_right = 0;
        int type_right = 0;
        int item_left = 0;
        int status_right = 0;
    };

    layout compute_layout(const Rectangle& avoid) const;
    layout layout_for(const Rectangle& panel) const;
    int row_at(const layout& l, Vector2 mouse, int row_count) const;

    bool visible_ = false;
    tab tab_ = tab::market;
    int selected_ = 0;
    int scroll_ = 0;
    bool dragging_ = false;
    Vector2 drag_offset_ {};
    press_kind pressed_kind_ = press_kind::none;
    int pressed_index_ = -1;
    Rectangle rect_ {};
    input_field focused_ = input_field::none;
    std::string price_text_ = "0";
    std::string quantity_text_ = "1";
    bool replace_on_type_ = false;
    bool prefill_price_ = true;
};
