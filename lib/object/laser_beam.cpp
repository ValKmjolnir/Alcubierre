#include <raylib.h>
#include <raymath.h>
#include <rlgl.h>
#include <cmath>

#include "object/effect_visuals.hpp"
#include "object/laser_beam.hpp"

laser_beam::laser_beam()
    : object()
    , start_{ 0.0f, 0.0f, 0.0f }
    , end_{ 0.0f, 0.0f, 10.0f }
    , color_r_(255)
    , color_g_(0)
    , color_b_(0)
    , color_alpha_(255)
    , width_(0.05f)
    , intensity_(1.0f)
    , active_(true)
    , firing_(false)
    , pulse_enabled_(false)
    , pulse_speed_(10.0f)
    , pulse_scale_(0.0f)
{
    visual_ = &effect_visuals::beam();
}

laser_beam::laser_beam(const Vector3& start, const Vector3& end, int r, int g, int b, int alpha)
    : object()
    , start_(start)
    , end_(end)
    , color_r_(r)
    , color_g_(g)
    , color_b_(b)
    , color_alpha_(alpha)
    , width_(0.05f)
    , intensity_(1.0f)
    , active_(true)
    , firing_(false)
    , pulse_enabled_(false)
    , pulse_speed_(10.0f)
    , pulse_scale_(0.0f)
{
    visual_ = &effect_visuals::beam();
}

laser_beam::~laser_beam() = default;

bool laser_beam::is_active() const {
    return active_;
}

void laser_beam::set_active(bool active) {
    active_ = active;
}

bool laser_beam::is_firing() const {
    return firing_;
}

void laser_beam::set_firing(bool firing) {
    firing_ = firing;
}

bool laser_beam::is_pulse_enabled() const {
    return pulse_enabled_;
}

void laser_beam::set_pulse_enabled(bool enabled) {
    pulse_enabled_ = enabled;
}

float laser_beam::pulse_speed() const {
    return pulse_speed_;
}

void laser_beam::set_pulse_speed(float speed) {
    pulse_speed_ = speed;
}

void laser_beam::trigger_flash() {
    if (pulse_enabled_ && pulse_speed_ > 0.0f) {
        pulse_scale_ = 1.0f;
    }
}

void laser_beam::update(float dt) {
    if (!active_) return;

    if (!firing_) {
        pulse_scale_ = 0.0f;
        return;
    }

    if (!pulse_enabled_ || pulse_speed_ <= 0.0f) {
        pulse_scale_ = 1.0f;
        return;
    }

    pulse_scale_ = fmaxf(0.0f, pulse_scale_ - pulse_speed_ * dt);
}

void laser_beam::draw(const camera_3d& /*cam*/, int /*window_height*/) const {
    if (!active_ || !firing_ || !visual_ || !visual_->ready) return;

    const float base_alpha = color_alpha_ / 255.0f;
    if (base_alpha <= 0.0f || pulse_scale_ <= 0.001f) {
        return;
    }

    float color_vec4[4] = {
        color_r_ / 255.0f,
        color_g_ / 255.0f,
        color_b_ / 255.0f,
        base_alpha
    };

    rlDisableDepthMask();
    BeginBlendMode(BLEND_ADDITIVE);
    BeginShaderMode(visual_->shader);

    SetShaderValue(visual_->shader, visual_->loc_color, color_vec4,
                   SHADER_UNIFORM_VEC4);
    SetShaderValue(visual_->shader, visual_->loc_intensity, &intensity_,
                   SHADER_UNIFORM_FLOAT);
    SetShaderValue(visual_->shader, visual_->loc_pulse, &pulse_scale_,
                   SHADER_UNIFORM_FLOAT);

    const float radius = width_ * 0.75f;
    const Color color = {
        static_cast<unsigned char>(color_r_),
        static_cast<unsigned char>(color_g_),
        static_cast<unsigned char>(color_b_),
        255
    };
    DrawCylinderEx(start_, end_, radius, radius, 8, color);

    EndShaderMode();
    EndBlendMode();
    rlEnableDepthMask();
}
