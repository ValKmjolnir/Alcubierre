#pragma once

#include <raylib.h>
#include <raymath.h>

#include <vector>

#include "object/object.hpp"

class mesh_renderer;

class asteroid_field: public object {
public:
    asteroid_field(mesh_renderer& renderer, unsigned int seed);

    void draw(const camera_3d& camera, int window_height) const override;
    void translate(const Vector3& delta) override;
    void set_preview_scale(float scale) override;
    bool blocks_line(const Vector3& from, const Vector3& to) const override;

private:
    struct rock {
        Vector3 position;
        Vector3 scale;
        float yaw_deg = 0.0f;
        float pitch_deg = 0.0f;
        Color albedo;
    };

    mesh_renderer* renderer_;
    const Mesh* rock_;
    float preview_scale_ = 1.0f;
    std::vector<rock> rocks_;
};
