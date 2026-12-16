#pragma once

#include <raylib.h>

#include "rendering/render_pass.hpp"

// Screen-space blur used by scene transitions; the black fade is drawn on top
// of the final frame so HUD elements fade together with the 3D scene.
class transition_renderer: public render_pass {
private:
    Shader shader_;
    bool shader_loaded_ = false;
    int loc_resolution_ = -1;
    int loc_amount_ = -1;
    float amount_ = 0.0f;

public:
    transition_renderer(const char* n, int w, int h): render_pass(n, w, h) {}

    void load() override;
    void unload() override;
    bool ready() const override {
        return enabled && shader_loaded_ && output.ready();
    }
    texture_handle& apply(const RenderTexture2D& texture, int width, int height) override;

    void set_amount(float amount);
};
