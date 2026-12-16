#include "rendering/transition.hpp"

#include <raymath.h>

#include "utils/draw_texture.hpp"
#include "utils/shader_manager.hpp"

void transition_renderer::load() {
    enabled = false;
    output.load(width, height);
    SetTextureFilter(output.get().texture, TEXTURE_FILTER_BILINEAR);
    SetTextureWrap(output.get().texture, TEXTURE_WRAP_CLAMP);

    auto res = shader_manager::instance().load("transition.vs", "transition.fs");
    shader_ = res.shader;
    shader_loaded_ = res.success;

    if (!shader_loaded_) {
        TraceLog(LOG_WARNING, "Transition shaders failed to load");
        return;
    }

    loc_resolution_ = GetShaderLocation(shader_, "resolution");
    loc_amount_ = GetShaderLocation(shader_, "amount");
}

void transition_renderer::unload() {
    output.unload();
    shader_loaded_ = false;
}

void transition_renderer::set_amount(float amount) {
    amount_ = Clamp(amount, 0.0f, 1.0f);
    enabled = amount_ > 0.001f;
}

texture_handle& transition_renderer::apply(const RenderTexture2D& texture,
                                           int width, int height) {
    if (!ready()) {
        BeginTextureMode(output.get());
        draw_texture_to_specific_screen(texture, width, height);
        EndTextureMode();
        return output;
    }

    float resolution[2] = { static_cast<float>(width), static_cast<float>(height) };
    SetShaderValue(shader_, loc_resolution_, resolution, SHADER_UNIFORM_VEC2);
    SetShaderValue(shader_, loc_amount_, &amount_, SHADER_UNIFORM_FLOAT);

    BeginTextureMode(output.get());
    BeginShaderMode(shader_);
    draw_texture_to_specific_screen(texture, width, height);
    EndShaderMode();
    EndTextureMode();

    return output;
}
