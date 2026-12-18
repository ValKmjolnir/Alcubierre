#pragma once

struct ui_metrics {
    float hud_scale;
    float menu_scale;
    int menu_min_width;
    int start_button_width;
    int start_button_height;
    int start_button_gap;
    int target_pin_top;
    int broadcast_max_lines;
};

const ui_metrics& ui_metrics_current();
int ui_scaled(int base, float scale, int minimum = 1);
