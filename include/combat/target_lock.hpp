#pragma once

// Acquire timing for one target lock. The duration comes from the locking
// ship's scan resolution and the target's signature radius, so larger hulls
// take longer to acquire unless the target is easy to resolve.
float target_lock_seconds(float scan_resolution, float signature_radius);

class target_lock {
public:
    static constexpr float kMinAcquireSeconds = 2.5f;
    static constexpr float kMaxAcquireSeconds = 12.0f;

    void reset();
    void set_duration(float seconds);

    // Advances the acquire timer; a locked target stays locked.
    void update(float dt);

    bool locked() const { return locked_; }
    float progress() const;
    float duration() const { return duration_; }
    float elapsed() const { return elapsed_; }

private:
    float elapsed_ = 0.0f;
    float duration_ = kMinAcquireSeconds;
    bool locked_ = false;
};
