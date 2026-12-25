#pragma once

#include <vector>

// A UI layer the game loop routes input to. Layers are registered once, in
// bottom-to-top order: blocking queries walk them all, while ESC and
// right-click go to the topmost layer that consumes them.
class modal_layer {
public:
    virtual ~modal_layer() = default;

    virtual bool visible() const = 0;

    // The layer owns the mouse: the pointer is over it, or it is being
    // dragged. Floating panels override this; full-screen ones claim the
    // pointer whenever they are visible.
    virtual bool captures_pointer() const { return visible(); }

    // Keep the settings menu from receiving input while this layer is up.
    virtual bool blocks_settings_input() const { return false; }

    // Return true when the layer consumed the event.
    virtual bool on_escape() { return false; }
    virtual bool on_right_click() { return false; }
};

class modal_stack {
public:
    void add(modal_layer& layer);
    const std::vector<modal_layer*>& layers() const { return layers_; }

    // Move a layer to sit just below `ceiling` (used to raise floating panels
    // while keeping popups and full-screen layers above them).
    void raise_before(modal_layer& layer, const modal_layer& ceiling);

    // Pointer capture for a drag/click gesture; cleared on mouse release.
    void capture_pointer(modal_layer& layer) { pointer_capture_ = &layer; }
    void release_pointer() { pointer_capture_ = nullptr; }
    const modal_layer* pointer_capture() const { return pointer_capture_; }
    modal_layer* top_pointer_layer() const;

    bool pointer_blocked() const;
    // True when a visible layer above `layer` currently owns the pointer.
    bool pointer_claimed_above(const modal_layer& layer) const;
    bool settings_input_blocked() const;

    bool escape();
    bool right_click();

private:
    std::vector<modal_layer*> layers_;
    const modal_layer* pointer_capture_ = nullptr;
};
