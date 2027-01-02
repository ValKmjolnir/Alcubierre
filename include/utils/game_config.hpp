#pragma once

class game_config {
private:
    bool should_exit = false;
    bool enable_grid_draw = false;
    bool enable_debug_hud = false;
    bool show_fps = false;
    bool enable_target_list = false;
    bool enable_bloom = true;
    bool enable_fxaa = true;

    int max_fps = 80;
    int black_hole_quality = 4;
    int camera_inertia = 10;
    int ssaa_scale = 125;
    int window_width = 1600;
    int window_height = 800;
    int last_save_slot = -1;

public:
    bool get_should_exit() const { return should_exit; }
    bool get_enable_grid_draw() const { return enable_grid_draw; }
    bool get_enable_debug_hud() const { return enable_debug_hud; }
    bool get_show_fps() const { return show_fps; }
    bool get_enable_target_list() const { return enable_target_list; }
    bool get_enable_bloom() const { return enable_bloom; }
    bool get_enable_fxaa() const { return enable_fxaa; }
    int get_max_fps() const { return max_fps; }
    int get_black_hole_quality() const { return black_hole_quality; }
    int get_camera_inertia() const { return camera_inertia; }
    int get_ssaa_scale() const { return ssaa_scale; }
    int get_resolution_width() const { return window_width; }
    int get_resolution_height() const { return window_height; }
    int get_last_save_slot() const { return last_save_slot; }

public:
    static game_config& singleton();
    void load();
    void save() const;
    void reset_to_defaults();
    void set_should_exit(bool flag);
    void set_enable_grid_draw(bool flag);
    void set_enable_debug_hud(bool flag);
    void set_show_fps(bool flag);
    void set_enable_target_list(bool flag);
    void set_enable_bloom(bool flag);
    void set_enable_fxaa(bool flag);
    void set_max_fps(int fps);
    void set_black_hole_quality(int quality);
    void set_camera_inertia(int inertia);
    void set_ssaa_scale(int percent);
    void set_resolution(int width, int height);
    void set_last_save_slot(int slot);
};

typedef void (game_config::*config_set_funcptr)(bool);
typedef bool (game_config::*config_get_funcptr)() const;
typedef void (game_config::*config_set_int_funcptr)(int);
typedef int (game_config::*config_get_int_funcptr)() const;
