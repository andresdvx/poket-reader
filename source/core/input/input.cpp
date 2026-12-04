#include <poket/input.hpp>

namespace poket {

InputManager::InputManager(ButtonBindings bindings) : bindings_(bindings) {}

void InputManager::update() {
    hidScanInput();
    pressed_ = hidKeysDown();
}

bool InputManager::pressed(Action action) const {
    switch (action) {
        case Action::Open: return (pressed_ & bindings_.open) != 0;
        case Action::Back: return (pressed_ & bindings_.back) != 0;
        case Action::Exit: return (pressed_ & bindings_.exit) != 0;
    }
    return false;
}

} // namespace poket
