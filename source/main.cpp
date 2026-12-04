#include <3ds.h>

#include <cstdio>

namespace poket {
namespace {

enum class Screen { Home, Library };

void drawMenu(PrintConsole& console, Screen screen) {
    consoleSelect(&console);
    consoleClear();

    if (screen == Screen::Home) {
        std::puts("Welcome to Poket Reader!\n\n[A] Open library");
    } else {
        std::puts("Library\n\nNo books yet.\n\n[B] Back");
    }

    std::puts("[START] Exit");
}

} // namespace

int run() {
    gfxInitDefault();

    PrintConsole top{};
    PrintConsole bottom{};
    consoleInit(GFX_TOP, &top);
    std::puts("POKET READER\n\nYour library in your pocket.\nVersion 0.0.1");
    consoleInit(GFX_BOTTOM, &bottom);

    Screen screen = Screen::Home;
    drawMenu(bottom, screen);

    while (aptMainLoop()) {
        hidScanInput();
        const u32 pressed = hidKeysDown();
        if (pressed & KEY_START) {
            break;
        }

        if (screen == Screen::Home && (pressed & KEY_A)) {
            screen = Screen::Library;
            drawMenu(bottom, screen);
        } else if (screen == Screen::Library && (pressed & KEY_B)) {
            screen = Screen::Home;
            drawMenu(bottom, screen);
        }

        gfxFlushBuffers();
        gfxSwapBuffers();
        gspWaitForVBlank();
    }

    gfxExit();
    return 0;
}

} // namespace poket

int main() {
    return poket::run();
}
