#pragma once

#include <raylib.h>

#include "clone/clone.hpp"
#include "economy/market.hpp"
#include "skills/skill.hpp"
#include "ui/modal_stack.hpp"
#include "ui/skills_tree.hpp"

struct player_info_context {
    int aurels = 0;
    const char* ship_name = "";
    const char* region = "";
    const char* system = "";
    const char* site = "";
    const market_state* market = nullptr;
};

enum class player_info_action {
    none,
    train_skill,
    queue_skill,
    dequeue_skill
};

struct player_info_result {
    player_info_action action = player_info_action::none;
    int skill_index = -1;
};

// Central pilot panel opened from the top of the left rail: wallet, skill
// training, the prerequisite tech tree and clone implants in one window.
class player_info_window: public modal_layer {
public:
    void open();
    void close();

    bool visible() const override { return visible_; }
    bool captures_pointer() const override;
    bool blocks_settings_input() const override { return false; }

    player_info_result update(const skill_state& skills,
                              const clone_state& clone,
                              const player_info_context& ctx);
    void draw(const skill_state& skills, const clone_state& clone,
              const player_info_context& ctx) const;

private:
    enum class tab {
        overview = 0,
        skills,
        implants,
        trades
    };

    struct layout {
        Rectangle panel {};
        Rectangle close {};
        Rectangle tabs[4] {};
        Rectangle content {};
        int padding = 0;
        int header_height = 0;
        int tab_height = 0;
    };

    enum class press_kind {
        none,
        close,
        tab
    };

    layout compute_layout() const;
    layout layout_for(const Rectangle& panel) const;
    Rectangle tree_area(const layout& l) const;

    void draw_overview(const skill_state& skills,
                       const clone_state& clone,
                       const player_info_context& ctx,
                       const Rectangle& area) const;
    void draw_skills(const skill_state& skills,
                     const layout& l) const;
    void draw_implants(const clone_state& clone,
                       const Rectangle& area) const;
    void draw_trades(const market_state* market,
                     const Rectangle& area) const;

    bool visible_ = false;
    tab tab_ = tab::overview;
    bool dragging_ = false;
    Vector2 drag_offset_ {};
    press_kind pressed_kind_ = press_kind::none;
    int pressed_index_ = -1;
    Rectangle rect_ {};
    skills_tree_view skills_tree_;
};
