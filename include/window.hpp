#pragma once

#include <raylib.h>
#include <raymath.h>

#include "rendering/warp.hpp"
#include "rendering/fxaa.hpp"
#include "rendering/bloom.hpp"
#include "rendering/downsample.hpp"
#include "rendering/transition.hpp"
#include "rendering/frame_graph.hpp"
#include "rendering/mesh_renderer.hpp"

#include <memory>
#include <string>
#include <unordered_map>

class game_window: public mesh_renderer {
private:
    int width_;
    int height_;

    // Main scene texture
    RenderTexture2D scene_texture_ {};
    float ssaa_factor_ = 1.25f;

    // Scene projection clip planes (world units, 1 unit = 10 m)
    float clip_near_ = 0.25f;
    float clip_far_ = 10000.0f;

    // Lit object shader (for cubes, grid, etc.)
    Shader lit_shader_;
    Material lit_material_;
    bool lit_shader_loaded_ = false;
    bool lit_lights_uploaded_ = false;
    int loc_object_color_;
    int loc_spec_strength_;
    int loc_shininess_;
    int loc_lorentz_velocity_ = -1;
    int loc_lorentz_bubble_center_ = -1;
    int loc_lorentz_bubble_radius_ = -1;

    // Stand-in albedo for surfaces without a texture
    Texture2D white_texture_ {};

    // Final tonemap blit
    Shader tonemap_shader_;
    bool tonemap_loaded_ = false;
    int loc_tonemap_exposure_ = -1;

    // Cached meshes for lit rendering
    Mesh cube_mesh_;
    bool cube_mesh_ready_ = false;

    frame_graph frame_graph_;
    warp_renderer* warp_pass_ = nullptr;
    bloom* bloom_pass_ = nullptr;
    fxaa_renderer* fxaa_pass_ = nullptr;
    transition_renderer* transition_pass_ = nullptr;

    void init_frame_graph();
    void unload_frame_graph();

    void load();
    void unload();
    void create_scene_texture();
    void init_lit_shader();
    void unload_lit_shader();

public:
    game_window(int width = 800, int height = 600, const char* title = "Game Window");
    ~game_window() override;

    void begin_drawing() { BeginDrawing(); }
    void end_drawing() { EndDrawing(); }

    // Resize the window and rebuild every render target that depends on it.
    // Returns false when the size is invalid, unchanged, or clamped away.
    bool set_resolution(int w, int h);
    bool set_ssaa_factor(float factor);
    float ssaa_factor() const { return ssaa_factor_; }

    // 3D camera methods
    // raylib's BeginMode3D hardcodes near 0.01 / far 1000, so the projection is
    // rebuilt here with the scene's own clip planes.
    void begin_mode_3d(const Camera3D& camera);
    void end_mode_3d() { EndMode3D(); }
    void set_clip_planes(float near_plane, float far_plane);
    float clip_near() const { return clip_near_; }
    float clip_far() const { return clip_far_; }

    // Draw methods using lit shader
    void draw_lit_mesh(const Mesh& mesh, const Matrix& transform,
                       const lit_surface& surface) override;
    void draw_cube(const Vector3& position, float width, float height, float length, int r, int g, int b);

    // Bloom post-processing
    void begin_scene_pass();
    void end_scene_pass();

    void apply();

    void set_bloom_enabled(bool enabled);
    void set_fxaa_enabled(bool enabled);
    void set_pass_timings_enabled(bool enabled);
    const std::unordered_map<std::string, double>& pass_timings() const;

    warp_renderer& get_warp_renderer();
    bloom& get_bloom_renderer();
    transition_renderer& get_transition_renderer();

    int width() const { return width_; }
    int height() const { return height_; }
};
