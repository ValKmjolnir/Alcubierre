#pragma once

#include <chrono>
#include <string>
#include <vector>
#include <memory>
#include <unordered_map>

#include "rendering/render_target.hpp"
#include "rendering/render_pass.hpp"

class frame_graph {
private:
    render_target target;
    std::vector<std::unique_ptr<render_pass>> passes;
    texture_handle result;

    bool timing_enabled_ = false;
    std::unordered_map<std::string, double> pass_timings_ms_;

public:
    template<typename T>
    T& add_pass(const char* name) {
        auto pass = std::make_unique<T>(
            name,
            target.get_width(),
            target.get_height()
        );
        T& ref = *pass;
        passes.push_back(std::move(pass));
        return ref;
    }

public:
    void set_timing_enabled(bool enabled) { timing_enabled_ = enabled; }
    const auto& get_pass_timings() const { return pass_timings_ms_; }

public:
    frame_graph(int w, int h): target(w, h) {}
    void load();
    void unload();
    void resize(int w, int h);
    texture_handle& execute(const RenderTexture2D& input, int width, int height);
};