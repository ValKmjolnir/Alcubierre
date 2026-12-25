#include "ui/modal_stack.hpp"

#include <algorithm>

void modal_stack::add(modal_layer& layer) {
    layers_.push_back(&layer);
}

void modal_stack::raise_before(modal_layer& layer,
                               const modal_layer& ceiling) {
    auto it = std::find(layers_.begin(), layers_.end(), &layer);
    if (it == layers_.end()) {
        return;
    }
    layers_.erase(it);
    auto ceiling_it = std::find(layers_.begin(), layers_.end(), &ceiling);
    if (ceiling_it == layers_.end()) {
        layers_.push_back(&layer);
    } else {
        layers_.insert(ceiling_it, &layer);
    }
}

modal_layer* modal_stack::top_pointer_layer() const {
    for (auto it = layers_.rbegin(); it != layers_.rend(); ++it) {
        if ((*it)->visible() && (*it)->captures_pointer()) {
            return *it;
        }
    }
    return nullptr;
}

bool modal_stack::pointer_blocked() const {
    if (pointer_capture_) {
        return true;
    }
    for (const modal_layer* layer : layers_) {
        if (layer->visible() && layer->captures_pointer()) {
            return true;
        }
    }
    return false;
}

bool modal_stack::pointer_claimed_above(const modal_layer& layer) const {
    if (pointer_capture_) {
        return pointer_capture_ != &layer;
    }
    for (auto it = layers_.rbegin(); it != layers_.rend(); ++it) {
        if (*it == &layer) {
            return false;
        }
        if ((*it)->visible() && (*it)->captures_pointer()) {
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
