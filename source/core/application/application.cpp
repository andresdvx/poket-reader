#include <poket/application.hpp>
#include <poket/filesystem.hpp>
#include <poket/input.hpp>
#include <poket/logger.hpp>

#include <atomic>
#include <cstdio>

namespace poket {
namespace {

enum class Screen { Home, Library };

void onAptEvent(APT_HookType event, void* data) {
    if (event == APTHOOK_ONRESTORE || event == APTHOOK_ONWAKEUP) {
        static_cast<std::atomic<bool>*>(data)->store(true);
    }
}

class ConsoleSession {
public:
    ConsoleSession() {
        gfxInitDefault();
        consoleInit(GFX_TOP, &top_);
        consoleInit(GFX_BOTTOM, &bottom_);
        aptHook(&hook_, onAptEvent, &redraw_);
    }

    ~ConsoleSession() {
        aptUnhook(&hook_);
        gfxExit();
    }

    ConsoleSession(const ConsoleSession&) = delete;
    ConsoleSession& operator=(const ConsoleSession&) = delete;

    bool needsRedraw() {
        return redraw_.exchange(false);
    }

    void draw(Screen screen, int storageError) {
        consoleSelect(&top_);
        consoleClear();
        std::puts("POKET READER\n\nYour library in your pocket.\nVersion 0.0.1");

        consoleSelect(&bottom_);
        consoleClear();
        if (screen == Screen::Home) {
            std::puts("Welcome to Poket Reader!\n\n[A] Open library");
        } else {
            std::puts("Library\n\nNo books yet.\n\n[B] Back");
        }
        std::puts("[START] Exit");

        if (storageError != 0) {
            std::printf("\nSD storage unavailable (error %d).\n", storageError);
        }
    }

    void present() {
        gfxFlushBuffers();
        gfxSwapBuffers();
        gspWaitForVBlank();
    }

private:
    PrintConsole top_{};
    PrintConsole bottom_{};
    aptHookCookie hook_{};
    std::atomic<bool> redraw_{true};
};

} // namespace

int run() {
    ConsoleSession console;
    initializeLogging();
    const int storageError = prepareStorage();
    if (storageError != 0) {
        logError("Preparing SD storage", storageError);
    }

    InputManager input;
    Screen screen = Screen::Home;
    while (aptMainLoop()) {
        input.update();
        if (input.pressed(Action::Exit)) {
            break;
        }

        const Screen previous = screen;
        if (screen == Screen::Home && input.pressed(Action::Open)) {
            screen = Screen::Library;
        } else if (screen == Screen::Library && input.pressed(Action::Back)) {
            screen = Screen::Home;
        }

        if (console.needsRedraw() || screen != previous) {
            console.draw(screen, storageError);
        }
        console.present();
    }
    return 0;
}

} // namespace poket
