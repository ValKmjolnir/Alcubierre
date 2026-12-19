#pragma once

#include <raylib.h>
#include <string>

class skybox {
public:
    skybox();
    ~skybox();

    // Draw the skybox
    void draw(const Camera3D& camera, Vector3 velocity);

    // Check if skybox is loaded
    bool is_loaded() const;

    // Set the random seed for star generation
    void set_seed(float seed);

    // The baked starfield cubemap, for shaders that need to sample the sky
    // themselves (the black hole lensing pass).
    static TextureCubemap shared_cubemap();

private:
    void init_mesh();
    void load_shader();
    void build_cubemap();
    bool load_cubemap_from_assets();
    void upload_cubemap(const unsigned char* pixels, int size);
    void unload_cubemap();

    Mesh mesh_;
    Shader shader_;
    Material material_;
    Material default_material_;
    TextureCubemap cubemap_ {};
    static TextureCubemap shared_texture_;
    bool is_loaded_;
    float seed_;
    int mvp_location_;
    int velocity_location_;
};
