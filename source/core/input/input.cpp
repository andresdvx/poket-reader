#include <poket/input.hpp>

namespace poket {

InputManager::InputManager(ButtonBindings bindings) : bindings_(bindings) {}

void InputManager::update() {
    hidScanInput();
    pressed_ = hidKeysDown();
}

bool InputManager::pressed(Action action) const {
    switch (action) {
        case Action::Select: return (pressed_ & bindings_.select) != 0;
        case Action::Back: return (pressed_ & bindings_.back) != 0;
        case Action::Exit: return (pressed_ & bindings_.exit) != 0;
        case Action::Previous: return (pressed_ & bindings_.previous) != 0;
        case Action::Next: return (pressed_ & bindings_.next) != 0;
        case Action::PreviousPage: return (pressed_ & bindings_.previousPage) != 0;
        case Action::NextPage: return (pressed_ & bindings_.nextPage) != 0;
        case Action::PreviousChapter: return (pressed_ & bindings_.previousChapter) != 0;
        case Action::NextChapter: return (pressed_ & bindings_.nextChapter) != 0;
        case Action::AddBookmark: return (pressed_ & bindings_.addBookmark) != 0;
        case Action::Bookmarks: return (pressed_ & bindings_.bookmarks) != 0;
        case Action::Remove: return (pressed_ & bindings_.remove) != 0;
        case Action::Settings: return (pressed_ & bindings_.settings) != 0;
    }
    return false;
}

std::optional<touchPosition> InputManager::touchPressed() const {
    if (!(pressed_ & KEY_TOUCH)) return std::nullopt;
    touchPosition position{};
    hidTouchRead(&position);
    return position;
}

} // namespace poket
