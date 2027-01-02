#pragma once

#include <raylib.h>

#include <string>
#include <vector>

#include "save/save.hpp"

class game_window;

enum class slot_screen_action {
    none,
    back,
    load,
    new_game,
    delete_slot,
    rename
};

struct slot_screen_result {
    slot_screen_action action = slot_screen_action::none;
    int slot = -1;
    std::string name;
};

// Title-page save-slot picker: six slots, summary rows, overwrite/delete
// confirmations and an inline rename editor.
class save_slot_screen {
public:
    explicit save_slot_screen(game_window& window);

    void open(const std::vector<save_slot_info>& slots);
    void close();
    void set_slots(const std::vector<save_slot_info>& slots);
    bool visible() const { return visible_; }
    void cancel_input();
    bool handle_escape();
    slot_screen_result update();
    void draw() const;

private:
    enum class press_kind {
        none,
        back,
        load,
        new_game,
        rename,
        delete_slot,
        confirm_ok,
        confirm_cancel,
        rename_ok,
        rename_cancel
    };

    struct layout {
        Rectangle panel {};
        Rectangle header {};
        Rectangle back {};
        Rectangle rows[kSaveSlotCount] {};
        Rectangle load_btn[kSaveSlotCount] {};
        Rectangle new_btn[kSaveSlotCount] {};
        Rectangle rename_btn[kSaveSlotCount] {};
        Rectangle delete_btn[kSaveSlotCount] {};
        Rectangle confirm_panel {};
        Rectangle confirm_ok {};
        Rectangle confirm_cancel {};
        Rectangle rename_panel {};
        Rectangle rename_field {};
        Rectangle rename_ok {};
        Rectangle rename_cancel {};
    };

    layout compute_layout() const;
    const save_slot_info* info_for(int slot) const;
    void begin_confirm_new(int slot);
    void begin_confirm_delete(int slot);
    void begin_rename(int slot);
    bool confirm_rename();

    game_window& window_;
    std::vector<save_slot_info> slots_;
    bool visible_ = false;
    int confirm_new_slot_ = -1;
    int confirm_delete_slot_ = -1;
    int rename_slot_ = -1;
    std::string rename_buffer_;
    press_kind pressed_kind_ = press_kind::none;
    int pressed_slot_ = -1;
};
