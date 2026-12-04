#pragma once

#include <3ds.h>
#include <optional>

namespace poket {

struct ButtonBindings {
    u32 select = KEY_A;
    u32 back = KEY_B;
    u32 exit = KEY_START;
    u32 previous = KEY_DUP;
    u32 next = KEY_DDOWN;
    u32 previousPage = KEY_L;
    u32 nextPage = KEY_R;
    u32 previousChapter = KEY_DLEFT;
    u32 nextChapter = KEY_DRIGHT;
    u32 addBookmark = KEY_SELECT;
    u32 bookmarks = KEY_Y;
    u32 remove = KEY_X;
    u32 settings = KEY_X;
};

enum class Action {
    Select, Back, Exit, Previous, Next, PreviousPage, NextPage, PreviousChapter, NextChapter,
    AddBookmark, Bookmarks, Remove, Settings
};

class InputManager {
public:
    explicit InputManager(ButtonBindings bindings = {});

    void update();
    bool pressed(Action action) const;
    std::optional<touchPosition> touchPressed() const;

private:
    ButtonBindings bindings_;
    u32 pressed_ = 0;
};

} // namespace poket
