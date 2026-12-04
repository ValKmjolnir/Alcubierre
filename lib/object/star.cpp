#include <raylib.h>
#include <raymath.h>
#include <rlgl.h>
#include <cmath>
#include <cstdint>
#include <map>

#include "object/star.hpp"
#include "utils/screen_projection.hpp"

Image generate_layered_star(int size, const Color& base_color);
Image generate_flare_dot(int size, const Color& base_color);

namespace {

constexpr float kDrawDistance = 20000.0f;

std::map<std::uint32_t, Texture2D> star_texture_cache;
std::map<std::uint32_t, Texture2D> flare_texture_cache;

std::uint32_t color_key(int r, int g, int b, int a) {
    return (std::uint32_t(r) << 24) | (std::uint32_t(g) << 16)
        | (std::uint32_t(b) << 8) | std::uint32_t(a);
}

Texture2D cached_star_texture(int r, int g, int b, int a) {
    const std::uint32_t key = color_key(r, g, b, a);
    auto found = star_texture_cache.find(key);
    if (found != star_texture_cache.end()) {
        return found->second;
    }

    const Color base_color {
        static_cast<unsigned char>(r),
        static_cast<unsigned char>(g),
        static_cast<unsigned char>(b),
        static_cast<unsigned char>(a)
    };

    Image img = generate_layered_star(512, base_color);
    Texture2D texture = LoadTextureFromImage(img);
    UnloadImage(img);
    star_texture_cache.emplace(key, texture);
    return texture;
}

Texture2D cached_flare_texture(int r, int g, int b, int a) {
    const std::uint32_t key = color_key(r, g, b, a);
    auto found = flare_texture_cache.find(key);
    if (found != flare_texture_cache.end()) {
        return found->second;
    }

    const Color base_color {
        static_cast<unsigned char>(r),
        static_cast<unsigned char>(g),
        static_cast<unsigned char>(b),
        static_cast<unsigned char>(a)
    };

    Image img = generate_flare_dot(64, base_color);
    Texture2D texture = LoadTextureFromImage(img);
    UnloadImage(img);
    flare_texture_cache.emplace(key, texture);
    return texture;
}

}

Color single_pixel(int x, int y, float center, const Color& base_color) {
    float dx = (x - center) / center;
    float dy = (y - center) / center;
    float dist = sqrtf(dx * dx + dy * dy);

    float intensity = 0.0f;
    float layer1 = 0.0f;
    float layer2 = 0.0f;
    float layer3 = 0.0f;
    if (dist <= 1.0f) {
        layer1 = powf(expf(-dist * 4.0f) * 1.0f, 1.4f) - expf(-4.0f) * 1.0f; // core
        layer2 = powf(expf(-dist * 2.0f) * 0.25f, 1.4f) - expf(-2.0f) * 0.25f;
        layer3 = powf(expf(-dist * 0.5f) * 0.125f, 1.4f) - expf(-0.5f) * 0.125f;
    }

    intensity = fmaxf(fmaxf(layer1, layer2), layer3);
    intensity = Clamp(intensity, 0.0f, 1.0f);

    float bump = expf(-(dist * dist) / (0.12f * 0.12f));
    intensity = Clamp(intensity * (1.0f + 0.15f * bump), 0.0f, 1.0f);

    float temp = 1.0f - dist * 0.3f;

    Color c;
    c.r = (unsigned char)(255 * temp * (base_color.r / 255.0f) * intensity);
    c.g = (unsigned char)(255 * temp * (base_color.g / 255.0f) * intensity);
    c.b = (unsigned char)(255 * temp * (base_color.b / 255.0f) * intensity);
    c.a = (unsigned char)(255 * temp * intensity);

    return c;
}

Image generate_layered_star(int size, const Color& base_color) {
    Image im = GenImageColor(size, size, BLANK);
    Color *pixels = (Color *)im.data;

    float center = size / 2.0f;
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            pixels[y * size + x] = single_pixel(x, y, center, base_color);
        }
    }

    return im;
}

Image generate_flare_dot(int size, const Color& base_color) {
    Image im = GenImageColor(size, size, BLANK);
    Color *pixels = (Color *)im.data;

    float center = size / 2.0f;
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            float dx = (x - center + 0.5f) / center;
            float dy = (y - center + 0.5f) / center;
            float intensity = expf(-(dx * dx + dy * dy) * 6.0f);

            Color c = base_color;
            c.a = (unsigned char)(base_color.a * intensity);
            pixels[y * size + x] = c;
        }
    }

    return im;
}

star::star()
    : directional_light()
    , object()
    , color_r_(255)
    , color_g_(200)
    , color_b_(100)
    , color_alpha_(255)
{
    sky_direction_ = Vector3 { 0.0f, 0.0f, 1.0f };
    directional_light::set_direction(Vector3Negate(sky_direction_));
    load_texture();
    load_flare_texture();
}

star::star(const Vector3& direction, int r, int g, int b, int alpha)
    : directional_light(Vector3Negate(Vector3Normalize(direction)),
                        { r / 255.0f, g / 255.0f, b / 255.0f }, 1.0f)
    , object()
    , color_r_(r)
    , color_g_(g)
    , color_b_(b)
    , color_alpha_(alpha)
{
    sky_direction_ = Vector3Normalize(direction);
    load_texture();
    load_flare_texture();
}

star::~star() = default;

void star::load_texture() {
    texture_ = cached_star_texture(color_r_, color_g_, color_b_, color_alpha_);
}

void star::load_flare_texture() {
    flare_texture_ = cached_flare_texture(color_r_, color_g_, color_b_, color_alpha_);
}

void star::set_sky_direction(const Vector3& direction) {
    sky_direction_ = Vector3Normalize(direction);
    directional_light::set_direction(Vector3Negate(sky_direction_));
}

void star::set_color(int r, int g, int b, int alpha) {
    color_r_ = r;
    color_g_ = g;
    color_b_ = b;
    color_alpha_ = alpha;

    // light color
    color_ = { r / 255.0f, g / 255.0f, b / 255.0f };

    load_texture();
    load_flare_texture();
}

Vector3 star::sky_position(const Vector3& camera_position) const {
    return Vector3Add(camera_position, Vector3Scale(sky_direction_, kDrawDistance));
}

void star::draw(const camera_3d& cam, int window_height) const {
    const Vector3 anchor = sky_position(cam.position());
    const float fov_factor = 2.0f * tanf(cam.fovy() * DEG2RAD / 2.0f);
    const float final_scale = scale_ * (kDrawDistance * fov_factor) / window_height;

    // The sprite holds a constant apparent size. DrawBillboard queues into the
    // rlgl batch, which only flushes at EndMode3D -- after every DrawMesh -- so
    // the quad would paint over the ships whenever the star is in front of the
    // camera. Flush it here, depth-free: it is a backdrop.
    rlDisableDepthTest();
    rlDisableDepthMask();
    DrawBillboard(cam.get_camera(), texture_, anchor, final_scale, WHITE);
    rlDrawRenderBatchActive();
    rlEnableDepthMask();
    rlEnableDepthTest();
}

Vector3 star::flare_position(const Vector3& camera_position) const {
    return sky_position(camera_position);
}

Vector2 star::draw_flare(const camera_3d& cam, int rt_width, int rt_height, int window_height) const {
    const float size = flare_thickness_ * (float)rt_height;
    Vector2 screen;
    if (!screen_projection::project(cam, rt_width, rt_height, sky_position(cam.position()),
                                    &screen, size)) {
        return Vector2 { -1.0f, -1.0f };
    }

    const Rectangle src = {
        0.0f, 0.0f,
        (float)flare_texture_.width, (float)flare_texture_.height
    };
    const Rectangle dst = {
        screen.x - size * 0.5f, screen.y - size * 0.5f, size, size
    };
    DrawTexturePro(flare_texture_, src, dst, Vector2 { 0.0f, 0.0f }, 0.0f, WHITE);

    return screen;
}
