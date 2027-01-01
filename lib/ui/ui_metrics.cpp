#include "ui/ui_metrics.hpp"

#include <raylib.h>

#include <cmath>

#include "ui/side_bar.hpp"

namespace {

struct layout_profile {
    int max_width;
    int max_height;
    ui_metrics metrics;
};

const layout_profile kProfiles[] = {
    { 640, 360, { 0.68f, 0.72f, 300, 220, 30, 10, 1, 4 } },
    { 800, 400, { 0.78f, 0.85f, 360, 250, 36, 12, 1, 5 } },
    { 1000000, 1000000, { 1.0f, 1.0f, 480, 280, 42, 14, 0, 6 } },
};

}

const ui_metrics& ui_metrics_current() {
    const int width = GetScreenWidth();
    const int height = GetScreenHeight();
    for (const layout_profile& profile : kProfiles) {
        if (width <= profile.max_width && height <= profile.max_height) {
            return profile.metrics;
        }
    }
    return kProfiles[sizeof(kProfiles) / sizeof(kProfiles[0]) - 1].metrics;
}

int ui_scaled(int base, float scale, int minimum) {
    const int value = int(lroundf(float(base) * scale));
    return value < minimum ? minimum : value;
}

int ui_window_left_limit() {
    return side_bar::width();
}
