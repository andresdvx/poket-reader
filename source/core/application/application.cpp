#include <poket/application.hpp>
#include <poket/filesystem.hpp>
#include <poket/input.hpp>
#include <poket/logger.hpp>
#include <poket/menu.hpp>

#include <atomic>
#include <cstdio>

namespace poket {
namespace {

void onAptEvent(APT_HookType event, void* data) {
    if (event == APTHOOK_ONRESTORE || event == APTHOOK_ONWAKEUP) {
        static_cast<std::atomic<bool>*>(data)->store(true);
    }
}

} // namespace

int run() {
    initializeLogging();
    MenuView view;
    if (const char* error = view.error()) {
        std::fprintf(stderr, "[Poket Reader] %s\n", error);
        return 1;
    }

    char storageWarning[48]{};
    const int storageError = prepareStorage();
    if (storageError != 0) {
        logError("Preparing SD storage", storageError);
        std::snprintf(storageWarning, sizeof(storageWarning),
                      "SD storage unavailable (error %d).", storageError);
    }

    std::atomic<bool> resumed{false};
    aptHookCookie hook{};
    aptHook(&hook, onAptEvent, &resumed);

    InputManager input;
    Screen screen = Screen::Home;
    MenuChoice focus = MenuChoice::Primary;
    bool dirty = true;
    while (aptMainLoop()) {
        input.update();
        if (input.pressed(Action::Exit)) break;

        const Screen previousScreen = screen;
        const MenuChoice previousFocus = focus;
        if (input.pressed(Action::Previous)) {
            focus = MenuChoice::Primary;
        } else if (input.pressed(Action::Next)) {
            focus = MenuChoice::Exit;
        }

        std::optional<MenuChoice> activated;
        if (screen == Screen::Library && input.pressed(Action::Back)) {
            activated = MenuChoice::Primary;
        } else if (const auto touch = input.touchPressed()) {
            activated = MenuView::hitTest(*touch);
        } else if (input.pressed(Action::Select)) {
            activated = focus;
        }

        if (activated == MenuChoice::Exit) break;
        if (activated == MenuChoice::Primary) {
            screen = screen == Screen::Home ? Screen::Library : Screen::Home;
            focus = MenuChoice::Primary;
        }

        const bool restored = resumed.exchange(false);
        dirty = dirty || restored || screen != previousScreen || focus != previousFocus;
        if (dirty) {
            dirty = !view.draw(screen, focus, storageError ? storageWarning : nullptr);
        }
        gspWaitForVBlank();
    }

    aptUnhook(&hook);
    return 0;
}

} // namespace poket
