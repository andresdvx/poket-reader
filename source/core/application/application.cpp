#include <poket/application.hpp>
#include <poket/filesystem.hpp>
#include <poket/input.hpp>
#include <poket/logger.hpp>
#include <poket/menu.hpp>

#include <atomic>
#include <cstdio>
#include <sys/stat.h>

namespace poket {
namespace {

void onAptEvent(APT_HookType event, void* data) {
    if (event == APTHOOK_ONRESTORE || event == APTHOOK_ONWAKEUP) {
        static_cast<std::atomic<bool>*>(data)->store(true);
    }
}

std::optional<ReaderChoice> readerChoice(const InputManager& input) {
    if (input.pressed(Action::Back)) return ReaderChoice::Back;
    if (input.pressed(Action::PreviousPage)) return ReaderChoice::PreviousPage;
    if (input.pressed(Action::NextPage)) return ReaderChoice::NextPage;
    if (input.pressed(Action::PreviousChapter)) return ReaderChoice::PreviousChapter;
    if (input.pressed(Action::NextChapter)) return ReaderChoice::NextChapter;
    if (const auto touch = input.touchPressed()) return MenuView::readerHitTest(*touch);
    return std::nullopt;
}

void turn(reader::Session& session, ReaderChoice choice) {
    switch (choice) {
        case ReaderChoice::PreviousPage: session.previousPage(); break;
        case ReaderChoice::NextPage: session.nextPage(); break;
        case ReaderChoice::PreviousChapter: session.previousChapter(); break;
        case ReaderChoice::NextChapter: session.nextChapter(); break;
        case ReaderChoice::Back: break;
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
    std::unique_ptr<reader::Session> reading;
    const auto bookPath = std::string(appDirectory) + "/read.epub";
    const char* notice = nullptr;
    bool dirty = true;
    while (aptMainLoop()) {
        input.update();
        if (input.pressed(Action::Exit)) break;

        if (reading) {
            if (const auto activated = readerChoice(input)) {
                notice = nullptr;
                if (*activated == ReaderChoice::Back) {
                    reading.reset();
                } else {
                    try {
                        turn(*reading, *activated);
                    } catch (const std::exception& error) {
                        std::fprintf(stderr, "[Poket Reader] %s\n", error.what());
                        notice = "Could not load that chapter.";
                    }
                }
                dirty = true;
            }
        } else {
            const MenuChoice previousFocus = focus;
            if (input.pressed(Action::Previous)) {
                focus = MenuChoice::Primary;
            } else if (input.pressed(Action::Next)) {
                focus = MenuChoice::Exit;
            }
            dirty = dirty || focus != previousFocus;

            std::optional<MenuChoice> activated;
            if (screen == Screen::Library && input.pressed(Action::Back)) {
                activated = MenuChoice::Back;
            } else if (const auto touch = input.touchPressed()) {
                activated = MenuView::hitTest(screen, *touch);
            } else if (input.pressed(Action::Select)) {
                activated = focus;
            }

            if (activated == MenuChoice::Exit) break;
            if (activated) {
                notice = nullptr;
                focus = MenuChoice::Primary;
                dirty = true;
                if (*activated == MenuChoice::Back) {
                    screen = Screen::Home;
                } else if (screen == Screen::Home) {
                    screen = Screen::Library;
                } else {
                    struct stat entry {};
                    if (::stat(bookPath.c_str(), &entry) != 0 || !S_ISREG(entry.st_mode)) {
                        notice = "Copy read.epub to the app folder.";
                    } else {
                        try {
                            reading = std::make_unique<reader::Session>(bookPath, MenuView::glyphAdvance);
                        } catch (const std::exception& error) {
                            std::fprintf(stderr, "[Poket Reader] %s\n", error.what());
                            notice = "Could not open this EPUB.";
                        }
                    }
                }
            }
        }

        dirty = resumed.exchange(false) || dirty;
        if (dirty) {
            if (reading) {
                dirty = !view.drawReader(*reading, notice);
            } else {
                const auto message = notice ? notice : storageError ? storageWarning : nullptr;
                dirty = !view.draw(screen, focus, message);
            }
        }
        gspWaitForVBlank();
    }

    aptUnhook(&hook);
    return 0;
}

} // namespace poket
