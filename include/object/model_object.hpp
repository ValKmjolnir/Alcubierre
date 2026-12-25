#pragma once

#include <raylib.h>

#include "object/object.hpp"

class mesh_renderer;

// Draws a .glb/.gltf through the engine's own lit shader instead of DrawModel,
// so imported ships keep the scene lighting and Blinn-Phong response.
// target_length rescales the model so its longest axis becomes that many world
// units, which doubles as the metre -> 10 m/unit conversion.
class model_object: public object {
public:
    model_object(mesh_renderer& renderer, const char* path, float target_length,
                 const Vector3& position, float yaw_deg = 0.0f,
                 Color tint = WHITE);
    ~model_object() override;

    model_object(const model_object&) = delete;
    model_object& operator=(const model_object&) = delete;

    void set_pose(const Vector3& position, float yaw_deg) override;
    void translate(const Vector3& delta) override;
    void set_preview_scale(float scale) override;
    void draw(const camera_3d& cam, int window_height) const override;
    bool blocks_line(const Vector3& from, const Vector3& to) const override;
    bool hits_mesh(const Vector3& from, const Vector3& to) const;
    bool hull_half_extents(Vector3& half_extents) const override;

    // Raw model-space (glTF) point/direction to world space, with the same
    // recentre, scale and yaw used for drawing.
    Vector3 model_to_world(const Vector3& model_point) const;
    Vector3 model_direction_to_world(const Vector3& model_direction) const;

    bool loaded() const { return loaded_; }
    int mesh_count() const { return model_ ? model_->meshCount : 0; }

private:
    void update_world();

    mesh_renderer* renderer_;
    Model* model_ = nullptr;
    bool loaded_ = false;
    Matrix world_ {};
    Matrix world_inv_ {};
    BoundingBox bounds_ {};
    Vector3 position_ {};
    float yaw_deg_ = 0.0f;
    float scale_ = 1.0f;
    float preview_scale_ = 1.0f;
    Vector3 center_ {};
    Color tint_ { 255, 255, 255, 255 };
};
