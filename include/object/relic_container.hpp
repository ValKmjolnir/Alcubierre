#pragma once

#include <raylib.h>

#include <memory>
#include <string>
#include <vector>

#include "combat/targetable.hpp"
#include "object/object.hpp"
#include "ship/player_fleet.hpp"

class mesh_renderer;
class model_object;

// Lootable cache placed in exploration sites. Opening it (the "hack" action)
// moves its contents to the ship and removes it from the site.
class relic_container: public object, public targetable {
public:
    relic_container(mesh_renderer& renderer, const char* model_path,
                    float model_length, const Vector3& position,
                    float yaw_deg, const char* name,
                    std::vector<cargo_entry> loot, Color tint = WHITE);
    ~relic_container() override;

    relic_container(const relic_container&) = delete;
    relic_container& operator=(const relic_container&) = delete;

    void draw(const camera_3d& cam, int window_height) const override;
    void translate(const Vector3& delta) override;
    void set_preview_scale(float scale) override;
    bool blocks_line(const Vector3& from, const Vector3& to) const override;

    target_kind kind() const override { return target_kind::container; }
    bool destroyed() const override { return looted_; }
    Vector3 aim_point() const override { return position_; }
    const char* target_name() const override { return name_.c_str(); }
    const char* target_type() const override { return "CONTAINER"; }
    float marker_length() const override { return length_; }
    ship_relation relation() const override { return ship_relation::neutral; }

    bool looted() const { return looted_; }
    void mark_looted() { looted_ = true; }
    std::vector<cargo_entry> take_loot();

private:
    std::unique_ptr<model_object> model_;
    std::string name_;
    Vector3 position_;
    float yaw_deg_;
    float length_;
    std::vector<cargo_entry> loot_;
    bool looted_ = false;
};
