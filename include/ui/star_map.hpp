#pragma once

#include <raylib.h>

#include <string>
#include <vector>

#include "scenes/map_marker.hpp"
#include "ui/modal_stack.hpp"

enum class star_map_action {
    none,
    warp_site,
    warp_signal
};

struct star_map_result {
    star_map_action action = star_map_action::none;
    scene_id destination = scene_id::fleet;
    int signal_index = -1;
};

// Full-screen two-level star map. Wheel zoom is continuous: the local grid
// detail fades out as the schematic system view fades in. The map freezes the
// simulation while it is open; selecting a site or resolved signal marker
// offers a WARP TO action on the info panel.
class star_map: public modal_layer {
public:
    star_map();

    void open(const std::vector<map_marker>& markers, const Vector3& focus,
              const char* system_name, const char* site_name);
    void close();
    bool visible() const override { return visible_; }
    bool blocks_settings_input() const override { return visible_; }
    bool on_escape() override;

    star_map_result update_input(int width, int height);
    void draw(int width, int height) const;

private:
    bool visible_ = false;
    std::vector<map_marker> markers_;
    Vector2 center_ {};
    float scale_ = 1.0f;
    float time_ = 0.0f;

    bool pressed_ = false;
    bool dragging_ = false;
    bool press_warp_ = false;
    Vector2 press_mouse_ {};
    Vector2 press_center_ {};
    int press_marker_ = -1;
    int selected_ = -1;

    std::string system_name_ = "KEPLER";
    std::string site_name_ = "GRID";
    Vector2 player_position_ {};

    bool system_view() const;
    float grid_alpha() const;
    float system_alpha() const;
    float marker_alpha(const map_marker& marker) const;
    bool marker_warpable(const map_marker& marker) const;
    Vector2 world_to_screen(const Vector2& world, int width, int height) const;
    Vector2 screen_to_world(const Vector2& screen, int width, int height) const;
    Vector2 marker_screen(const map_marker& marker, int width, int height) const;
    int marker_at(const Vector2& mouse, int width, int height) const;
    const map_marker* first_of(map_marker_kind kind) const;
    float marker_distance(float x, float z) const;

    void draw_grid_layer(int width, int height, float alpha) const;
    void draw_system_layer(int width, int height, float alpha) const;
    void draw_markers(int width, int height) const;
    void draw_header(int width, int height) const;
    void draw_info_panel(int width, int height) const;
    void draw_scale_bar(int width, int height) const;
};
