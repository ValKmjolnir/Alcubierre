#include "ui/modal_stack.hpp"

void modal_stack::add(modal_layer& layer) {
    layers_.push_back(&layer);
}

bool modal_stack::pointer_blocked() const {
    for (const modal_layer* layer : layers_) {
        if (layer->visible() && layer->captures_pointer()) {
            return true;
        }
    }
    return false;
}

bool modal_stack::settings_input_blocked() const {
    for (const modal_layer* layer : layers_) {
        if (layer->visible() && layer->blocks_settings_input()) {
            return true;
        }
    }
    return false;
}

bool modal_stack::escape() {
    for (auto it = layers_.rbegin(); it != layers_.rend(); ++it) {
        if ((*it)->on_escape()) {
            return true;
        }
    }
    return false;
}

bool modal_stack::right_click() {
    for (auto it = layers_.rbegin(); it != layers_.rend(); ++it) {
        if ((*it)->on_right_click()) {
            return true;
        }
    }
    return false;
}
