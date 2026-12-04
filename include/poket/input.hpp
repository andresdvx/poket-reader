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
};

enum class Action { Select, Back, Exit, Previous, Next };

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
