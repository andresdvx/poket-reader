#pragma once

#include <3ds.h>

namespace poket {

struct ButtonBindings {
    u32 open = KEY_A;
    u32 back = KEY_B;
    u32 exit = KEY_START;
};

enum class Action { Open, Back, Exit };

class InputManager {
public:
    explicit InputManager(ButtonBindings bindings = {});

    void update();
    bool pressed(Action action) const;

private:
    ButtonBindings bindings_;
    u32 pressed_ = 0;
};

} // namespace poket
