#include <raylib.h>
#include <raymath.h>
#include <rlgl.h>

#include "window.hpp"
#include "lighting_system.hpp"
#include "object/effect_visuals.hpp"
#include "utils/material_manager.hpp"
#include "utils/shader_manager.hpp"
#include "utils/draw_texture.hpp"

game_window::game_window(int width, int height, const char* title):
    width_(width), height_(height),
    frame_graph_(width, height) {

    InitWindow(width_, height_, title);
    rlEnableBackfaceCulling();

    load();
}

game_window::~game_window() {
    unload();

    effect_visuals::unload();
    shader_manager::instance().unload_all();

    rlDisableBackfaceCulling();
    CloseWindow();
}

void game_window::init_frame_graph() {
    frame_graph_.add_pass<downsample_renderer>("downsample");
    warp_pass_ = &frame_graph_.add_pass<warp_renderer>("warp");
    bloom_pass_ = &frame_graph_.add_pass<bloom>("bloom");
    fxaa_pass_ = &frame_graph_.add_pass<fxaa_renderer>("fxaa");
    transition_pass_ = &frame_graph_.add_pass<transition_renderer>("transition");

    frame_graph_.load();
}

void game_window::unload_frame_graph() {
    frame_graph_.unload();
}

void game_window::create_scene_texture() {
    if (scene_texture_.id > 0) {
        UnloadRenderTexture(scene_texture_);
    }

    // SSAA texture if ssaa_factor_ > 1.0
    scene_texture_ = LoadRenderTexture(
        static_cast<int>(width_ * ssaa_factor_),
        static_cast<int>(height_ * ssaa_factor_)
    );

    // Set texture filtering
    SetTextureFilter(scene_texture_.texture, TEXTURE_FILTER_BILINEAR);
    SetTextureWrap(scene_texture_.texture, TEXTURE_WRAP_CLAMP);
}

void game_window::load() {
    create_scene_texture();

    init_frame_graph();
    init_lit_shader();

    Image white = GenImageColor(1, 1, WHITE);
    white_texture_ = LoadTextureFromImage(white);
    UnloadImage(white);

    auto tonemap_res = shader_manager::instance().load("tonemap.vs", "tonemap.fs");
    tonemap_shader_ = tonemap_res.shader;
    tonemap_loaded_ = tonemap_res.success;
    if (tonemap_loaded_) {
        loc_tonemap_exposure_ = GetShaderLocation(tonemap_shader_, "exposure");
    }
}

void game_window::unload() {
    if (white_texture_.id > 0) {
        UnloadTexture(white_texture_);
        white_texture_ = { 0 };
    }

    UnloadRenderTexture(scene_texture_);

    unload_frame_graph();
    unload_lit_shader();
}

bool game_window::set_resolution(int w, int h) {
    if (w <= 0 || h <= 0) {
        return false;
    }

    const int monitor_width = GetMonitorWidth(GetCurrentMonitor());
    const int monitor_height = GetMonitorHeight(GetCurrentMonitor());
    if (w > monitor_width) {
        w = monitor_width;
    }
    if (h > monitor_height) {
        h = monitor_height;
    }

    if (w == width_ && h == height_) {
        return false;
    }

    SetWindowSize(w, h);
    width_ = w;
    height_ = h;

    create_scene_texture();
    frame_graph_.resize(w, h);
    return true;
}

bool game_window::set_ssaa_factor(float factor) {
    if (factor < 1.0f) {
        factor = 1.0f;
    }
    if (factor > 2.0f) {
        factor = 2.0f;
    }
    if (fabsf(factor - ssaa_factor_) < 1e-4f) {
        return false;
    }
    ssaa_factor_ = factor;
    create_scene_texture();
    return true;
}

void game_window::begin_scene_pass() {
    if (lit_shader_loaded_) {
        lighting_system::instance().apply_to_shader(lit_shader_);
        Vector3 lorentz_velocity { 0.0f, 0.0f, 0.0f };
        Vector3 bubble_world_center { 0.0f, 0.0f, 0.0f };
        float bubble_world_radius = 0.0f;
        if (warp_pass_ != nullptr) {
            lorentz_velocity = warp_pass_->get_relativity_velocity();
            bubble_world_center = warp_pass_->get_bubble_world_center();
            bubble_world_radius = warp_pass_->get_bubble_world_radius();
        }
        rlEnableShader(lit_shader_.id);
        rlSetUniform(loc_lorentz_velocity_, &lorentz_velocity,
                     RL_SHADER_UNIFORM_VEC3, 1);
        rlSetUniform(loc_lorentz_bubble_center_, &bubble_world_center,
                     RL_SHADER_UNIFORM_VEC3, 1);
        rlSetUniform(loc_lorentz_bubble_radius_, &bubble_world_radius,
                     RL_SHADER_UNIFORM_FLOAT, 1);
        lit_lights_uploaded_ = true;
    }

    // Always render to texture, regardless of bloom enabled state
    // This allows toggling bloom without changing the render path
    BeginTextureMode(scene_texture_);
    ClearBackground(BLACK);
}

void game_window::end_scene_pass() {
    EndTextureMode();
    lit_lights_uploaded_ = false;
}

void game_window::apply() {
    auto& out = frame_graph_.execute(scene_texture_, width_, height_);

    if (!tonemap_loaded_) {
        draw_texture_to_specific_screen(out.get(), width_, height_);
        return;
    }

    float exposure = get_warp_renderer().get_exposure();
    SetShaderValue(tonemap_shader_, loc_tonemap_exposure_, &exposure, SHADER_UNIFORM_FLOAT);

    BeginShaderMode(tonemap_shader_);
    draw_texture_to_specific_screen(out.get(), width_, height_);
    EndShaderMode();
}

void game_window::begin_mode_3d(const Camera3D& camera) {
    BeginMode3D(camera);

    const float aspect = static_cast<float>(GetScreenWidth()) / static_cast<float>(GetScreenHeight());
    rlSetMatrixProjection(MatrixPerspective(
        static_cast<double>(camera.fovy) * DEG2RAD,
        static_cast<double>(aspect),
        static_cast<double>(clip_near_),
        static_cast<double>(clip_far_)));
}

void game_window::set_clip_planes(float near_plane, float far_plane) {
    clip_near_ = near_plane;
    clip_far_ = far_plane;
}

void game_window::draw_lit_mesh(const Mesh& mesh, const Matrix& transform,
                                const lit_surface& surface) {
    if (!lit_shader_loaded_) {
        return;
    }

    if (!lit_lights_uploaded_) {
        lighting_system::instance().apply_to_shader(lit_shader_);
    }

    float color_vec3[3] = {
        surface.albedo.r / 255.0f,
        surface.albedo.g / 255.0f,
        surface.albedo.b / 255.0f
    };
    // SetShaderValue re-binds the program per call; upload the mesh params
    // with a single bind instead.
    rlEnableShader(lit_shader_.id);
    rlSetUniform(loc_object_color_, color_vec3, RL_SHADER_UNIFORM_VEC3, 1);
    rlSetUniform(loc_spec_strength_, &surface.spec_strength, RL_SHADER_UNIFORM_FLOAT, 1);
    rlSetUniform(loc_shininess_, &surface.shininess, RL_SHADER_UNIFORM_FLOAT, 1);

    Texture2D albedo = (surface.texture.id > 0) ? surface.texture : white_texture_;
    lit_material_.maps[MATERIAL_MAP_DIFFUSE].texture = albedo;

    DrawMesh(mesh, lit_material_, transform);
}

void game_window::draw_cube(const Vector3& position, float width, float height, float length, int r, int g, int b) {
    if (lit_shader_loaded_ && cube_mesh_ready_) {
        Matrix transform = MatrixScale(width, height, length);
        transform = MatrixMultiply(transform, MatrixTranslate(position.x, position.y, position.z));
        lit_surface surface;
        surface.albedo = Color {
            static_cast<unsigned char>(r),
            static_cast<unsigned char>(g),
            static_cast<unsigned char>(b),
            255
        };
        draw_lit_mesh(cube_mesh_, transform, surface);
    } else {
        // Fallback to raylib default
        const Color color = {
            static_cast<unsigned char>(r),
            static_cast<unsigned char>(g),
            static_cast<unsigned char>(b),
            255
        };
        DrawCube(position, width, height, length, color);
    }
}

void game_window::init_lit_shader() {
    auto lit_vs_res = shader_manager::instance().load("lit_object.vs", "lit_object.fs");
    lit_shader_ = lit_vs_res.shader;
    lit_shader_loaded_ = lit_vs_res.success;

    if (!lit_shader_loaded_) {
        TraceLog(LOG_WARNING, "Lit object shader failed to load");
        return;
    }

    // Initialize material
    lit_material_ = LoadMaterialDefault();
    lit_material_.shader = lit_shader_;

    loc_object_color_ = GetShaderLocation(lit_shader_, "objectColor");
    loc_spec_strength_ = GetShaderLocation(lit_shader_, "specStrength");
    loc_shininess_ = GetShaderLocation(lit_shader_, "shininess");
    loc_lorentz_velocity_ = GetShaderLocation(lit_shader_, "lorentzVelocity");
    loc_lorentz_bubble_center_ = GetShaderLocation(lit_shader_, "lorentzBubbleCenter");
    loc_lorentz_bubble_radius_ = GetShaderLocation(lit_shader_, "lorentzBubbleRadius");

    // Create cube mesh (unit cube, will be scaled)
    cube_mesh_ = GenMeshCube(1.0f, 1.0f, 1.0f);
    cube_mesh_ready_ = true;
}

void game_window::unload_lit_shader() {
    if (lit_shader_loaded_) {
        // draw_lit_mesh() points the diffuse map at the white texture or at a
        // model's own texture; clear it so UnloadMaterial does not free a
        // texture owned elsewhere.
        lit_material_.maps[MATERIAL_MAP_DIFFUSE].texture = Texture2D { 0 };
        safe_unload_material(lit_material_);
        lit_shader_loaded_ = false;
    }
    if (cube_mesh_ready_) {
        UnloadMesh(cube_mesh_);
        cube_mesh_ready_ = false;
    }
}

warp_renderer& game_window::get_warp_renderer() {
    return *warp_pass_;
}

bloom& game_window::get_bloom_renderer() {
    return *bloom_pass_;
}

transition_renderer& game_window::get_transition_renderer() {
    return *transition_pass_;
}

void game_window::set_bloom_enabled(bool enabled) {
    bloom_pass_->set_enabled(enabled);
}

void game_window::set_fxaa_enabled(bool enabled) {
    fxaa_pass_->set_enabled(enabled);
}

void game_window::set_pass_timings_enabled(bool enabled) {
    frame_graph_.set_timing_enabled(enabled);
}

const std::unordered_map<std::string, double>& game_window::pass_timings() const {
    return frame_graph_.get_pass_timings();
}