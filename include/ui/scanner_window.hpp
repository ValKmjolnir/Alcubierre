#pragma once

#include <raylib.h>

#include "ui/modal_stack.hpp"

struct scan_state;
struct anomaly_state;

struct scanner_probe_info {
    int in_space = 0;
    int in_cargo = 0;
};

enum class scanner_action {
    none,
    scan,
    warp,
    warp_anomaly,
    launch_probe,
    recall_probes
};

struct scanner_window_result {
    scanner_action action = scanner_action::none;
    int index = -1;
};

// Draggable probe scanner panel: lists the current system's signals (probe
// scanned) and anomalies (visible on arrival), launches and recalls probes,
// starts a scan cycle and warps to resolved signals or open anomalies.
class scanner_window: public modal_layer {
public:
    void open();
    void close();

    bool visible() const override { return visible_; }
    bool captures_pointer() const override;
    bool blocks_settings_input() const override { return false; }

    scanner_window_result update(const scan_state& scan,
                                 const anomaly_state& anomalies,
                                 const scanner_probe_info& probes,
                                 const char* current_system);
    void draw(const scan_state& scan, const anomaly_state& anomalies,
              const scanner_probe_info& probes,
              const char* current_system) const;

private:
    enum class tab {
        signals,
        anomalies
    };

    struct layout {
        Rectangle panel {};
        Rectangle close {};
        Rectangle action {};
        int padding = 0;
        int header_height = 0;
        int tab_height = 0;
        Rectangle tab_signals {};
        Rectangle tab_anomalies {};
        int rows_top = 0;
        int rows_bottom = 0;
        int row_height = 0;
        int rows_visible = 0;
        int probe_row_top = 0;
        int probe_row_height = 0;
        Rectangle launch {};
        Rectangle recall {};
    };

    enum class press_kind {
        none,
        close,
        row,
        action,
        tab,
        launch,
        recall
    };

    layout initial_layout() const;
    layout layout_for(const Rectangle& panel) const;
    int row_at(const layout& l, Vector2 mouse, int row_count) const;

    bool visible_ = false;
    tab tab_ = tab::signals;
    int selected_ = -1;
    int scroll_ = 0;
    bool dragging_ = false;
    Vector2 drag_offset_ {};
    press_kind pressed_kind_ = press_kind::none;
    tab pressed_tab_ = tab::signals;
    int pressed_index_ = -1;
    Rectangle rect_ {};
};
