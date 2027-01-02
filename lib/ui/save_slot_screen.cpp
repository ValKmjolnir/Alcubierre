#include "ui/save_slot_screen.hpp"

#include <raymath.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <ctime>

#include "ship/ship_class.hpp"
#include "ui/ui_metrics.hpp"
#include "ui/ui_theme.hpp"
#include "window.hpp"

namespace {

constexpr size_t kMaxSlotNameLength = 16;

std::string uppercase(const char* text) {
    if (!text) {
        return "";
    }
    std::string out(text);
    for (char& c : out) {
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
    return out;
}

std::string format_save_time(uint64_t timestamp) {
    if (timestamp == 0) {
        return "--";
    }
    const std::time_t raw = static_cast<std::time_t>(timestamp);
    std::tm local {};
#if defined(_WIN32)
    localtime_s(&local, &raw);
#else
    localtime_r(&raw, &local);
#endif
    char buffer[32];
    if (std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M", &local)
        == 0) {
        return "--";
    }
    return buffer;
}

std::string slot_default_name(int slot) {
    return "SLOT " + std::to_string(slot + 1);
}

int fit_font(const std::string& text, int max_width, int font_size,
             int min_font) {
    int font = font_size;
    while (font > min_font && MeasureText(text.c_str(), font) > max_width) {
        font--;
    }
    return font;
}

void draw_fit_text(const std::string& text, int x, int y, int max_width,
                   int font_size, int min_font, Color color) {
    const int font = fit_font(text, max_width, font_size, min_font);
    DrawText(text.c_str(), x, y, font, color);
}

void draw_small_button(const Rectangle& rect, const char* label,
                       bool enabled, bool hovered, int font_size) {
    Color fill = ui_title_style::fill;
    Color border = ui_title_style::border;
    Color text_color = ui_title_style::text_dim;
    if (enabled) {
        if (hovered) {
            fill = ui_title_style::fill_hover;
            border = ui_title_style::border_active;
            text_color = WHITE;
        } else {
            text_color = ui_title_style::text;
        }
    }
    DrawRectangleRec(rect, fill);
    DrawRectangleLinesEx(rect, 1.0f, border);
    const int width = MeasureText(label, font_size);
    DrawText(label,
             int(rect.x + (rect.width - width) * 0.5f),
             int(rect.y + (rect.height - font_size) * 0.5f),
             font_size, text_color);
}

bool point_in(const Vector2& point, const Rectangle& rect) {
    return rect.width > 0.0f && rect.height > 0.0f
        && CheckCollisionPointRec(point, rect);
}

}

save_slot_screen::save_slot_screen(game_window& window) : window_(window) {}

void save_slot_screen::open(const std::vector<save_slot_info>& slots) {
    slots_ = slots;
    visible_ = true;
    confirm_new_slot_ = -1;
    confirm_delete_slot_ = -1;
    rename_slot_ = -1;
    rename_buffer_.clear();
    pressed_kind_ = press_kind::none;
    pressed_slot_ = -1;
}

void save_slot_screen::close() {
    visible_ = false;
    confirm_new_slot_ = -1;
    confirm_delete_slot_ = -1;
    rename_slot_ = -1;
    rename_buffer_.clear();
    pressed_kind_ = press_kind::none;
    pressed_slot_ = -1;
}

void save_slot_screen::set_slots(const std::vector<save_slot_info>& slots) {
    slots_ = slots;
}

void save_slot_screen::cancel_input() {
    pressed_kind_ = press_kind::none;
    pressed_slot_ = -1;
}

bool save_slot_screen::handle_escape() {
    if (!visible_) {
        return false;
    }
    if (rename_slot_ >= 0) {
        rename_slot_ = -1;
        rename_buffer_.clear();
        cancel_input();
        return true;
    }
    if (confirm_new_slot_ >= 0 || confirm_delete_slot_ >= 0) {
        confirm_new_slot_ = -1;
        confirm_delete_slot_ = -1;
        cancel_input();
        return true;
    }
    close();
    return true;
}

const save_slot_info* save_slot_screen::info_for(int slot) const {
    for (const save_slot_info& info : slots_) {
        if (info.index == slot) {
            return &info;
        }
    }
    return nullptr;
}

void save_slot_screen::begin_confirm_new(int slot) {
    confirm_new_slot_ = slot;
    confirm_delete_slot_ = -1;
    cancel_input();
}

void save_slot_screen::begin_confirm_delete(int slot) {
    confirm_delete_slot_ = slot;
    confirm_new_slot_ = -1;
    cancel_input();
}

void save_slot_screen::begin_rename(int slot) {
    rename_slot_ = slot;
    rename_buffer_.clear();
    if (const save_slot_info* info = info_for(slot)) {
        rename_buffer_ = info->name;
    }
    confirm_new_slot_ = -1;
    confirm_delete_slot_ = -1;
    cancel_input();
}

bool save_slot_screen::confirm_rename() {
    if (rename_slot_ < 0) {
        return false;
    }
    while (!rename_buffer_.empty()
           && rename_buffer_.back() == ' ') {
        rename_buffer_.pop_back();
    }
    size_t start = 0;
    while (start < rename_buffer_.size()
           && rename_buffer_[start] == ' ') {
        start++;
    }
    if (start > 0) {
        rename_buffer_.erase(0, start);
    }
    return true;
}

save_slot_screen::layout save_slot_screen::compute_layout() const {
    const float s = ui_metrics_current().menu_scale;
    layout l;
    const int margin = ui_scaled(10, s, 6);
    const int pad = ui_scaled(12, s, 6);
    const int header_h = ui_scaled(42, s, 26);
    const int footer_h = ui_scaled(40, s, 26);
    const int row_gap = ui_scaled(4, s, 2);
    const int max_height = window_.height() - margin * 2;
    const int max_row_height = ui_scaled(64, s, 40);
    const int available_rows = max_height - header_h - footer_h
        - pad * 2 - row_gap * (kSaveSlotCount - 1);
    int row_h = std::min(max_row_height, available_rows / kSaveSlotCount);
    row_h = std::max(row_h, 26);
    const int panel_w = std::min(
        window_.width() - margin * 2, ui_scaled(1000, s, 560));
    const int panel_h = pad * 2 + header_h + footer_h
        + row_h * kSaveSlotCount + row_gap * (kSaveSlotCount - 1);
    l.panel = {
        float((window_.width() - panel_w) / 2),
        float((window_.height() - panel_h) / 2),
        float(panel_w),
        float(panel_h)
    };
    l.header = {
        l.panel.x + pad, l.panel.y + pad,
        l.panel.width - pad * 2, float(header_h)
    };
    const int btn_w = std::max(ui_scaled(58, s, 36), 28);
    const int btn_h = std::max(row_h - ui_scaled(10, s, 6), 16);
    const int btn_gap = ui_scaled(5, s, 3);
    const int row_left = int(l.panel.x) + pad;
    const int row_width = int(l.panel.width) - pad * 2;
    const int rows_top = int(l.panel.y + pad + header_h);
    for (int i = 0; i < kSaveSlotCount; i++) {
        const int y = rows_top + i * (row_h + row_gap);
        l.rows[i] = {
            float(row_left), float(y), float(row_width), float(row_h)
        };
        const int button_x = row_left + row_width - pad
            - (btn_w * 4 + btn_gap * 3);
        const int button_y = y + (row_h - btn_h) / 2;
        Rectangle* rects[4] = {
            &l.load_btn[i], &l.new_btn[i],
            &l.rename_btn[i], &l.delete_btn[i]
        };
        for (int k = 0; k < 4; k++) {
            *rects[k] = {
                float(button_x + k * (btn_w + btn_gap)), float(button_y),
                float(btn_w), float(btn_h)
            };
        }
    }
    const int back_w = ui_scaled(150, s, 86);
    const int back_h = ui_scaled(26, s, 18);
    l.back = {
        float(row_left),
        float(l.panel.y + l.panel.height - pad - back_h),
        float(back_w), float(back_h)
    };

    const int dialog_w = std::min(
        window_.width() - margin * 2, ui_scaled(520, s, 320));
    const int dialog_h = ui_scaled(170, s, 112);
    l.confirm_panel = {
        float((window_.width() - dialog_w) / 2),
        float((window_.height() - dialog_h) / 2),
        float(dialog_w), float(dialog_h)
    };
    const int dlg_btn_w = ui_scaled(130, s, 84);
    const int dlg_btn_h = ui_scaled(28, s, 20);
    const int dlg_gap = ui_scaled(14, s, 8);
    const int dlg_y = int(l.confirm_panel.y + l.confirm_panel.height)
        - pad - dlg_btn_h;
    const int dlg_total = dlg_btn_w * 2 + dlg_gap;
    const int dlg_x = int(l.confirm_panel.x
        + (l.confirm_panel.width - dlg_total) * 0.5f);
    l.confirm_ok = {
        float(dlg_x), float(dlg_y), float(dlg_btn_w), float(dlg_btn_h)
    };
    l.confirm_cancel = {
        float(dlg_x + dlg_btn_w + dlg_gap), float(dlg_y),
        float(dlg_btn_w), float(dlg_btn_h)
    };

    l.rename_panel = l.confirm_panel;
    const int field_h = ui_scaled(30, s, 22);
    l.rename_field = {
        l.confirm_panel.x + pad,
        l.confirm_panel.y + ui_scaled(64, s, 42),
        l.confirm_panel.width - pad * 2,
        float(field_h)
    };
    l.rename_ok = l.confirm_ok;
    l.rename_cancel = l.confirm_cancel;
    return l;
}

slot_screen_result save_slot_screen::update() {
    slot_screen_result result;
    if (!visible_) {
        return result;
    }
    const layout l = compute_layout();
    const Vector2 mouse = GetMousePosition();

    if (rename_slot_ >= 0) {
        if (IsKeyPressed(KEY_BACKSPACE) && !rename_buffer_.empty()) {
            rename_buffer_.pop_back();
        }
        int ch = 0;
        while ((ch = GetCharPressed()) > 0) {
            if (ch < 32 || ch >= 127
                || rename_buffer_.size() >= kMaxSlotNameLength) {
                continue;
            }
            const char c = static_cast<char>(
                std::toupper(static_cast<unsigned char>(ch)));
            rename_buffer_.push_back(c);
        }
        if (IsKeyPressed(KEY_ENTER)
            || IsKeyPressed(KEY_KP_ENTER)) {
            if (confirm_rename()) {
                result.action = slot_screen_action::rename;
                result.slot = rename_slot_;
                result.name = rename_buffer_;
                rename_slot_ = -1;
                rename_buffer_.clear();
                return result;
            }
        }
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            if (point_in(mouse, l.rename_ok)) {
                pressed_kind_ = press_kind::rename_ok;
            } else if (point_in(mouse, l.rename_cancel)) {
                pressed_kind_ = press_kind::rename_cancel;
            } else {
                pressed_kind_ = press_kind::none;
            }
        }
        if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
            const bool ok = pressed_kind_ == press_kind::rename_ok
                && point_in(mouse, l.rename_ok);
            const bool cancel = pressed_kind_ == press_kind::rename_cancel
                && point_in(mouse, l.rename_cancel);
            pressed_kind_ = press_kind::none;
            if (ok && confirm_rename()) {
                result.action = slot_screen_action::rename;
                result.slot = rename_slot_;
                result.name = rename_buffer_;
                rename_slot_ = -1;
                rename_buffer_.clear();
                return result;
            }
            if (cancel) {
                rename_slot_ = -1;
                rename_buffer_.clear();
            }
        }
        return result;
    }

    if (confirm_new_slot_ >= 0 || confirm_delete_slot_ >= 0) {
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            if (point_in(mouse, l.confirm_ok)) {
                pressed_kind_ = press_kind::confirm_ok;
            } else if (point_in(mouse, l.confirm_cancel)) {
                pressed_kind_ = press_kind::confirm_cancel;
            } else {
                pressed_kind_ = press_kind::none;
            }
        }
        if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
            const bool ok = pressed_kind_ == press_kind::confirm_ok
                && point_in(mouse, l.confirm_ok);
            const bool cancel = pressed_kind_ == press_kind::confirm_cancel
                && point_in(mouse, l.confirm_cancel);
            pressed_kind_ = press_kind::none;
            if (ok) {
                if (confirm_new_slot_ >= 0) {
                    result.action = slot_screen_action::new_game;
                    result.slot = confirm_new_slot_;
                    close();
                    return result;
                }
                result.action = slot_screen_action::delete_slot;
                result.slot = confirm_delete_slot_;
                confirm_delete_slot_ = -1;
                return result;
            }
            if (cancel) {
                confirm_new_slot_ = -1;
                confirm_delete_slot_ = -1;
            }
        }
        return result;
    }

    if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
        pressed_kind_ = press_kind::none;
        pressed_slot_ = -1;
        if (point_in(mouse, l.back)) {
            pressed_kind_ = press_kind::back;
        } else {
            for (int i = 0; i < kSaveSlotCount; i++) {
                if (point_in(mouse, l.load_btn[i])) {
                    pressed_kind_ = press_kind::load;
                    pressed_slot_ = i;
                } else if (point_in(mouse, l.new_btn[i])) {
                    pressed_kind_ = press_kind::new_game;
                    pressed_slot_ = i;
                } else if (point_in(mouse, l.rename_btn[i])) {
                    pressed_kind_ = press_kind::rename;
                    pressed_slot_ = i;
                } else if (point_in(mouse, l.delete_btn[i])) {
                    pressed_kind_ = press_kind::delete_slot;
                    pressed_slot_ = i;
                }
                if (pressed_kind_ != press_kind::none) {
                    break;
                }
            }
        }
    }

    if (!IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
        return result;
    }
    const press_kind pressed = pressed_kind_;
    const int pressed_slot = pressed_slot_;
    pressed_kind_ = press_kind::none;
    pressed_slot_ = -1;

    if (pressed == press_kind::back && point_in(mouse, l.back)) {
        result.action = slot_screen_action::back;
        close();
        return result;
    }
    if (pressed_slot < 0 || pressed_slot >= kSaveSlotCount) {
        return result;
    }
    const Rectangle* target_rect = nullptr;
    switch (pressed) {
    case press_kind::load: target_rect = &l.load_btn[pressed_slot]; break;
    case press_kind::new_game: target_rect = &l.new_btn[pressed_slot]; break;
    case press_kind::rename: target_rect = &l.rename_btn[pressed_slot]; break;
    case press_kind::delete_slot:
        target_rect = &l.delete_btn[pressed_slot];
        break;
    default: break;
    }
    if (!target_rect || !point_in(mouse, *target_rect)) {
        return result;
    }

    const save_slot_info* info = info_for(pressed_slot);
    const bool occupied = info && info->exists;
    const bool valid = info && info->valid;
    switch (pressed) {
    case press_kind::load:
        if (valid) {
            result.action = slot_screen_action::load;
            result.slot = pressed_slot;
            close();
        }
        break;
    case press_kind::new_game:
        if (occupied) {
            begin_confirm_new(pressed_slot);
        } else {
            result.action = slot_screen_action::new_game;
            result.slot = pressed_slot;
            close();
        }
        break;
    case press_kind::rename:
        if (valid) {
            begin_rename(pressed_slot);
        }
        break;
    case press_kind::delete_slot:
        if (occupied) {
            begin_confirm_delete(pressed_slot);
        }
        break;
    default:
        break;
    }
    return result;
}

void save_slot_screen::draw() const {
    if (!visible_) {
        return;
    }
    const layout l = compute_layout();
    const float s = ui_metrics_current().menu_scale;
    const Vector2 mouse = GetMousePosition();
    const int width = window_.width();
    const int height = window_.height();

    DrawRectangle(0, 0, width, height, Color { 0, 0, 0, 130 });

    const int title_font = ui_scaled(22, s, 13);
    const int row_font = ui_scaled(15, s, 10);
    const int summary_font = ui_scaled(12, s, 8);
    const int button_font = ui_scaled(11, s, 8);
    const int pad = ui_scaled(12, s, 6);

    DrawRectangleRec(l.panel, ui_title_style::fill);
    DrawRectangleLinesEx(l.panel, 1.0f, ui_title_style::border);
    DrawText("SELECT SAVE SLOT",
             int(l.panel.x + pad),
             int(l.panel.y + pad + (l.header.height - title_font) * 0.5f),
             title_font, Color { 235, 244, 255, 255 });
    DrawRectangle(int(l.panel.x + pad),
                  int(l.header.y + l.header.height - 2),
                  int(l.header.width), 1, ui_title_style::border);

    for (int i = 0; i < kSaveSlotCount; i++) {
        const Rectangle row = l.rows[i];
        const save_slot_info* info = info_for(i);
        const bool occupied = info && info->exists;
        const bool valid = info && info->valid;
        const bool corrupt = info && info->corrupt;
        const float row_s = 1.0f;
        DrawRectangleRec(row, Color { 10, 14, 20, 150 });
        DrawRectangleLinesEx(row, row_s, Color { 0, 221, 255, 45 });

        const std::string default_name = slot_default_name(i);
        std::string display_name = default_name;
        if (valid && info && !info->name.empty()) {
            display_name += "  " + info->name;
        }
        const int text_x = int(row.x + pad);
        const int text_y = int(row.y + ui_scaled(5, s, 2));
        const int summary_y = int(row.y + row.height * 0.5f
            + ui_scaled(2, s, 1));
        const int left_width = int(
            l.load_btn[i].x - row.x - pad - ui_scaled(8, s, 4));

        Color name_color = ui_title_style::text;
        if (corrupt) {
            name_color = Color { 255, 106, 90, 255 };
        } else if (!occupied) {
            name_color = ui_title_style::text_dim;
        }
        draw_fit_text(display_name, text_x, text_y, left_width,
                      row_font, 8, name_color);

        std::string summary;
        Color summary_color = ui_title_style::text_dim;
        if (!occupied) {
            summary = "EMPTY SLOT";
        } else if (corrupt) {
            summary = "SAVE CORRUPTED";
            summary_color = Color { 255, 150, 120, 230 };
        } else if (valid && info) {
            char aurels[32];
            snprintf(aurels, sizeof(aurels), "%d AURELS", info->aurels);
            const std::string ship = info->has_ship
                ? (find_ship_class(info->ship_class.c_str())
                    ? uppercase(find_ship_class(
                        info->ship_class.c_str())->name)
                    : uppercase(info->ship_class.c_str()))
                : "NO SHIP";
            const std::string location = !info->system.empty()
                ? info->system + " / " + info->site
                : "--";
            summary = format_save_time(info->saved_at) + "  |  "
                + location + "  |  " + ship + "  |  " + aurels;
        }
        draw_fit_text(summary, text_x, summary_y, left_width,
                      summary_font, 7, summary_color);

        const bool hovered = CheckCollisionPointRec(mouse, row);
        (void)hovered;
        const bool can_load = valid;
        const bool can_new = true;
        const bool can_rename = valid;
        const bool can_delete = occupied;
        const bool press_on = pressed_slot_ == i;
        draw_small_button(l.load_btn[i], "LOAD", can_load,
                          can_load && CheckCollisionPointRec(
                              mouse, l.load_btn[i]),
                          button_font);
        draw_small_button(l.new_btn[i], "NEW", can_new,
                          can_new && CheckCollisionPointRec(
                              mouse, l.new_btn[i]),
                          button_font);
        draw_small_button(l.rename_btn[i], "RENAME", can_rename,
                          can_rename && CheckCollisionPointRec(
                              mouse, l.rename_btn[i]),
                          button_font);
        draw_small_button(l.delete_btn[i], "DELETE", can_delete,
                          can_delete && CheckCollisionPointRec(
                              mouse, l.delete_btn[i]),
                          button_font);
        (void)press_on;
    }

    draw_small_button(l.back, "BACK", true,
                      CheckCollisionPointRec(mouse, l.back), button_font);
    const char* hint = "ESC: BACK";
    const int hint_width = MeasureText(hint, summary_font);
    DrawText(hint,
             int(l.panel.x + l.panel.width - pad - hint_width),
             int(l.back.y + (l.back.height - summary_font) * 0.5f),
             summary_font, ui_title_style::text_dim);

    if (rename_slot_ >= 0) {
        DrawRectangle(0, 0, width, height, Color { 0, 0, 0, 170 });
        const Rectangle p = l.rename_panel;
        DrawRectangleRec(p, ui_title_style::fill);
        DrawRectangleLinesEx(p, 1.0f, ui_title_style::border_active);
        char title[64];
        snprintf(title, sizeof(title), "RENAME SLOT %d",
                 rename_slot_ + 1);
        const int title_w = MeasureText(title, title_font);
        DrawText(title, int(p.x + (p.width - title_w) * 0.5f),
                 int(p.y + ui_scaled(14, s, 8)),
                 title_font, Color { 235, 244, 255, 255 });

        DrawRectangleRec(l.rename_field, Color { 10, 14, 20, 240 });
        DrawRectangleLinesEx(l.rename_field, 1.0f,
                             ui_title_style::border_active);
        const std::string display = rename_buffer_ + "_";
        draw_fit_text(display, int(l.rename_field.x + pad),
                      int(l.rename_field.y
                          + (l.rename_field.height - row_font) * 0.5f),
                      int(l.rename_field.width - pad * 2),
                      row_font, 8, Color { 235, 244, 255, 255 });
        const int max_chars_w = int(l.rename_field.width - pad * 2);
        char limit_text[64];
        snprintf(limit_text, sizeof(limit_text), "%d/%d  ENTER TO SAVE",
                 int(rename_buffer_.size()), int(kMaxSlotNameLength));
        draw_fit_text(limit_text, int(l.rename_field.x),
                      int(l.rename_field.y + l.rename_field.height
                          + ui_scaled(6, s, 3)),
                      max_chars_w, summary_font, 7,
                      ui_title_style::text_dim);

        draw_small_button(l.rename_ok, "OK", true,
                          CheckCollisionPointRec(mouse, l.rename_ok),
                          button_font);
        draw_small_button(l.rename_cancel, "CANCEL", true,
                          CheckCollisionPointRec(mouse, l.rename_cancel),
                          button_font);
        return;
    }

    if (confirm_new_slot_ >= 0 || confirm_delete_slot_ >= 0) {
        DrawRectangle(0, 0, width, height, Color { 0, 0, 0, 170 });
        const Rectangle p = l.confirm_panel;
        DrawRectangleRec(p, ui_title_style::fill);
        DrawRectangleLinesEx(p, 1.0f, ui_title_style::border_active);
        char title[80];
        char detail[128];
        if (confirm_new_slot_ >= 0) {
            snprintf(title, sizeof(title), "OVERWRITE SLOT %d?",
                     confirm_new_slot_ + 1);
            snprintf(detail, sizeof(detail),
                     "THIS WILL DELETE THE EXISTING SAVE IN THIS SLOT.");
        } else {
            snprintf(title, sizeof(title), "DELETE SLOT %d?",
                     confirm_delete_slot_ + 1);
            snprintf(detail, sizeof(detail),
                     "THIS WILL REMOVE THE SAVE PERMANENTLY.");
        }
        const int title_w = MeasureText(title, title_font);
        DrawText(title, int(p.x + (p.width - title_w) * 0.5f),
                 int(p.y + ui_scaled(26, s, 16)),
                 title_font, Color { 235, 244, 255, 255 });
        const int detail_w = MeasureText(detail, summary_font);
        DrawText(detail, int(p.x + (p.width - detail_w) * 0.5f),
                 int(p.y + ui_scaled(76, s, 48)),
                 summary_font, ui_title_style::text_dim);
        draw_small_button(l.confirm_ok, "CONFIRM", true,
                          CheckCollisionPointRec(mouse, l.confirm_ok),
                          button_font);
        draw_small_button(l.confirm_cancel, "CANCEL", true,
                          CheckCollisionPointRec(mouse, l.confirm_cancel),
                          button_font);
    }
}
