#include <raylib.h>
#include <raymath.h>
#include <rlgl.h>
#include <algorithm>
#include <cstdio>

#include "lighting_system.hpp"

lighting_system& lighting_system::instance() {
    static lighting_system inst;
    return inst;
}

void lighting_system::add(light* light) {
    if (!light) {
        return;
    }
    if (std::find(lights_.begin(), lights_.end(), light) != lights_.end()) {
        return;
    }

    lights_.push_back(light);
}

void lighting_system::remove(light* light) {
    lights_.erase(
        std::remove(lights_.begin(), lights_.end(), light),
        lights_.end()
    );
}

void lighting_system::clear() {
    lights_.clear();
}

int lighting_system::apply_to_shader(Shader shader) const {
    if (locs_.shader_id != shader.id) {
        locs_.shader_id = shader.id;
        locs_.count = GetShaderLocation(shader, "light_count");
        locs_.view_pos = GetShaderLocation(shader, "viewPos");
        locs_.position.clear();
        locs_.color.clear();
        locs_.intensity.clear();
        locs_.type.clear();
        locs_.direction.clear();
        locs_.ground_color.clear();
        locs_.cutoff.clear();
        locs_.inner_cutoff.clear();
        locs_.range.clear();
    }

    int active_count = 0;
    rlEnableShader(shader.id);

    for (const auto& l : lights_) {
        if (!l || !l->is_active()) {
            continue;
        }

        while (locs_.position.size() <= static_cast<std::size_t>(active_count)) {
            char name[64];
            int index = static_cast<int>(locs_.position.size());

            snprintf(name, sizeof(name), "lights[%d].position", index);
            locs_.position.push_back(GetShaderLocation(shader, name));
            snprintf(name, sizeof(name), "lights[%d].color", index);
            locs_.color.push_back(GetShaderLocation(shader, name));
            snprintf(name, sizeof(name), "lights[%d].intensity", index);
            locs_.intensity.push_back(GetShaderLocation(shader, name));
            snprintf(name, sizeof(name), "lights[%d].type", index);
            locs_.type.push_back(GetShaderLocation(shader, name));
            snprintf(name, sizeof(name), "lights[%d].direction", index);
            locs_.direction.push_back(GetShaderLocation(shader, name));
            snprintf(name, sizeof(name), "lights[%d].groundColor", index);
            locs_.ground_color.push_back(GetShaderLocation(shader, name));
            snprintf(name, sizeof(name), "lights[%d].cutoff", index);
            locs_.cutoff.push_back(GetShaderLocation(shader, name));
            snprintf(name, sizeof(name), "lights[%d].innerCutoff", index);
            locs_.inner_cutoff.push_back(GetShaderLocation(shader, name));
            snprintf(name, sizeof(name), "lights[%d].range", index);
            locs_.range.push_back(GetShaderLocation(shader, name));
        }

        int loc_pos = locs_.position[active_count];
        int loc_color = locs_.color[active_count];
        int loc_intensity = locs_.intensity[active_count];
        int loc_type = locs_.type[active_count];
        int loc_direction = locs_.direction[active_count];
        int loc_ground = locs_.ground_color[active_count];
        int loc_cutoff = locs_.cutoff[active_count];
        int loc_inner_cutoff = locs_.inner_cutoff[active_count];
        int loc_range = locs_.range[active_count];

        // Pass position
        if (loc_pos >= 0) {
            Vector3 pos = l->position();
            float pos_data[3] = { pos.x, pos.y, pos.z };
            rlSetUniform(loc_pos, pos_data, RL_SHADER_UNIFORM_VEC3, 1);
        }

        // Pass color
        if (loc_color >= 0) {
            Vector3 col = l->color();
            float col_data[3] = { col.x, col.y, col.z };
            rlSetUniform(loc_color, col_data, RL_SHADER_UNIFORM_VEC3, 1);
        }

        // Pass intensity
        if (loc_intensity >= 0) {
            float intensity = l->intensity();
            rlSetUniform(loc_intensity, &intensity, RL_SHADER_UNIFORM_FLOAT, 1);
        }

        // Pass type
        if (loc_type >= 0) {
            float type_val = static_cast<float>(l->type());
            rlSetUniform(loc_type, &type_val, RL_SHADER_UNIFORM_FLOAT, 1);
        }

        // Pass direction
        if (loc_direction >= 0) {
            Vector3 dir = l->direction();
            float dir_data[3] = { dir.x, dir.y, dir.z };
            rlSetUniform(loc_direction, dir_data, RL_SHADER_UNIFORM_VEC3, 1);
        }

        // Pass ground color
        if (loc_ground >= 0) {
            Vector3 ground = l->ground_color();
            float ground_data[3] = { ground.x, ground.y, ground.z };
            rlSetUniform(loc_ground, ground_data, RL_SHADER_UNIFORM_VEC3, 1);
        }

        // Pass spot cone angles
        if (loc_cutoff >= 0) {
            float cutoff = l->cutoff();
            rlSetUniform(loc_cutoff, &cutoff, RL_SHADER_UNIFORM_FLOAT, 1);
        }
        if (loc_inner_cutoff >= 0) {
            float inner = l->inner_cutoff();
            rlSetUniform(loc_inner_cutoff, &inner, RL_SHADER_UNIFORM_FLOAT, 1);
        }
        if (loc_range >= 0) {
            float range = l->range();
            rlSetUniform(loc_range, &range, RL_SHADER_UNIFORM_FLOAT, 1);
        }

        active_count++;
    }

    if (locs_.count >= 0) {
        rlSetUniform(locs_.count, &active_count, RL_SHADER_UNIFORM_INT, 1);
    }

    if (locs_.view_pos >= 0) {
        float view_data[3] = { view_position_.x, view_position_.y, view_position_.z };
        rlSetUniform(locs_.view_pos, view_data, RL_SHADER_UNIFORM_VEC3, 1);
    }

    return active_count;
}

int lighting_system::active_light_count() const {
    int count = 0;
    for (const auto& l : lights_) {
        if (l && l->is_active()) count++;
    }
    return count;
}
