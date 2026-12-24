#pragma once

#include <raylib.h>

#include "scenes/scene_id.hpp"
#include "ui/modal_stack.hpp"

class station_storage;
struct manufacturing_state;

enum class market_window_action {
    none,
    buy,
    sell,
    refine,
    manufacture_start,
    manufacture_claim
};

struct market_window_result {
    market_window_action action = market_window_action::none;
    const char* item_id = nullptr;
    int quantity = 0;
};

class market_window: public modal_layer {
public:
    void open(const Rectangle& avoid);
    void close();

    bool visible() const override { return visible_; }
    bool captures_pointer() const override;
    bool blocks_settings_input() const override { return false; }

    market_window_result update(const station_storage& storage,
                                const manufacturing_state& manufacturing,
                                scene_id station, int aurels,
                                const Rectangle& avoid);
    void draw(const station_storage& storage,
              const manufacturing_state& manufacturing,
              scene_id station, int aurels,
              const Rectangle& avoid) const;

private:
    enum class tab {
        market,
        refinery,
        industry
    };

    enum class press_kind {
        none,
        close,
        tab_market,
        tab_refinery,
        tab_industry,
        row,
        action
    };

    struct layout {
        Rectangle panel {};
        Rectangle close {};
        Rectangle tab_market {};
        Rectangle tab_refinery {};
        Rectangle tab_industry {};
        Rectangle actions[4] {};
        int action_count = 0;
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
};
