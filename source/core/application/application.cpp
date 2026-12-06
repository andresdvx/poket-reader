#include <poket/application.hpp>
#include <poket/filesystem.hpp>
#include <poket/input.hpp>
#include <poket/library.hpp>
#include <poket/logger.hpp>
#include <poket/menu.hpp>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <tuple>

namespace poket {
namespace {

using Clock = std::chrono::steady_clock;
constexpr std::string_view sdRoot = "sdmc:/";
constexpr std::array themes{"Light", "Dark", "Sepia", "Paper"};

enum class Screen { Home, Library, Browser, Details, ConfirmRemove, Reading, Bookmarks, Settings, Contents, About };

void onAptEvent(APT_HookType event, void* data) {
    if (event == APTHOOK_ONRESTORE || event == APTHOOK_ONWAKEUP) {
        static_cast<std::atomic<bool>*>(data)->store(true);
    }
}

std::optional<ReaderChoice> readerChoice(const InputManager& input, const MenuView& view, bool controlsVisible) {
    if (input.pressed(Action::Back)) return ReaderChoice::Back;
    if (input.pressed(Action::PreviousPage)) return ReaderChoice::PreviousPage;
    if (input.pressed(Action::NextPage)) return ReaderChoice::NextPage;
    if (input.pressed(Action::PreviousChapter)) return ReaderChoice::PreviousChapter;
    if (input.pressed(Action::NextChapter)) return ReaderChoice::NextChapter;
    if (input.pressed(Action::AddBookmark)) return ReaderChoice::AddBookmark;
    if (input.pressed(Action::Bookmarks)) return ReaderChoice::Bookmarks;
    if (input.pressed(Action::Settings)) return ReaderChoice::Settings;
    if (input.pressed(Action::Select)) return ReaderChoice::Contents;
    if (controlsVisible) {
        if (const auto touch = input.touchPressed()) return view.readerHitTest(*touch);
    }
    return std::nullopt;
}

class Application {
public:
    Application(MenuView& view, std::string storage, int storageError)
        : view_(view), library_(std::move(storage)) {
        view_.setPreferences(library_.preferences());
        prepareHome();
        if (storageError) notice_ = "SD storage unavailable.";
        if (library_.recovered()) {
            notice_ = "Library recovered from a saved copy.";
            saveAt_ = Clock::now() + std::chrono::seconds(2);
        }
    }

    void loop();

private:
    void navigate(Screen screen);
    void updateList();
    void openDirectory(const std::string& path, bool chooseFolder);
    void prepareHome();
    void loadCover(std::size_t index, const epub::Book* imported = nullptr);
    void homeAction(HomeChoice choice);
    void refreshFolder();
    void prepareCatalogPage();
    void libraryAction(LibraryChoice choice);
    void openDetails(std::size_t index, const epub::Book* imported = nullptr);
    void openBook(std::size_t index, const reader::Location* bookmark = nullptr,
                  std::unique_ptr<reader::Session> session = nullptr);
    std::unique_ptr<reader::Session> startSession(const std::string& path);
    void adjustSettings(int direction);
    void activate();
    void back();
    void read(ReaderChoice choice);
    void recordProgress();
    void persist();
    void report(const std::exception& error, const char* notice);
    bool draw();

    MenuView& view_;
    Library library_;
    Screen screen_ = Screen::Home;
    std::size_t selected_ = 0;
    std::optional<std::size_t> recentBook_;
    std::size_t currentBook_ = 0;
    bool exit_ = false;
    bool dirty_ = true;
    bool saveFailed_ = false;
    const char* notice_ = nullptr;
    std::optional<Clock::time_point> saveAt_;
    std::optional<Clock::time_point> controlsUntil_;
    std::vector<BrowserEntry> folderEntries_;
    std::vector<CatalogEntry> catalog_;
    std::optional<std::size_t> loadedCatalogPage_;
    bool folderAvailable_ = false;
    bool choosingFolder_ = false;
    bool folderBookDetails_ = false;
    std::string directory_;
    std::vector<BrowserEntry> browser_;
    ListPage list_;
    std::unique_ptr<reader::Session> reading_;
};

void Application::navigate(Screen screen) {
    screen_ = screen;
    controlsUntil_.reset();
    selected_ = 0;
    notice_ = nullptr;
    dirty_ = true;
    if (screen_ == Screen::Home) prepareHome();
    updateList();
}

void Application::prepareHome() {
    recentBook_ = library_.mostRecentRead();
    selected_ = static_cast<std::size_t>(recentBook_ ? HomeChoice::Continue : HomeChoice::Library);
    if (recentBook_) loadCover(*recentBook_);
    else view_.setCover(std::nullopt);
}

void Application::homeAction(HomeChoice choice) {
    switch (choice) {
        case HomeChoice::Continue:
            if (!recentBook_) return;
            try {
                refreshFolder();
                openBook(*recentBook_);
            } catch (const epub::Error& error) {
                report(error, "Could not open the last book. Check its EPUB on the SD card.");
            }
            break;
        case HomeChoice::Library:
            refreshFolder();
            navigate(Screen::Library);
            break;
        case HomeChoice::Exit:
            exit_ = true;
            break;
    }
}

void Application::updateList() {
    list_ = {};
    const auto& books = library_.books();
    switch (screen_) {
        case Screen::Library:
            list_.title = "Library";
            list_.subtitle = shortenUtf8(library_.booksFolder(), 96);
            list_.hint = "L/R  Shelves    X  Folder    SELECT  Refresh";
            catalog_ = buildCatalog(library_, folderEntries_);
            loadedCatalogPage_.reset();
            for (const auto& entry : catalog_) {
                list_.rows.push_back({shortenUtf8(entry.title, 192), {}});
            }
            break;
        case Screen::Browser:
            list_.title = choosingFolder_ ? "Choose books folder" : "Browse SD card";
            list_.subtitle = shortenUtf8(directory_, 96);
            if (choosingFolder_) list_.rows.push_back({"Use this folder", {}});
            list_.rows.push_back({directory_ == sdRoot ? "Back to library" : "Parent folder", {}});
            for (const auto& entry : browser_) {
                list_.rows.push_back({entry.name, entry.directory ? "Folder" : "EPUB"});
            }
            break;
        case Screen::Details: {
            const auto& book = books.at(currentBook_);
            list_.title = book.title;
            list_.subtitle = book.author;
            list_.showCover = true;
            list_.rows = {{book.progress ? "Resume reading" : "Start reading",
                           book.progress ? std::to_string(book.percent) + "% read" : ""},
                          {"Bookmarks", std::to_string(book.bookmarks.size()) + " saved"}};
            if (!folderBookDetails_) list_.rows.push_back({"Remove from library", {}});
            break;
        }
        case Screen::ConfirmRemove:
            list_.title = "Remove from library?";
            list_.subtitle = books.at(currentBook_).title;
            list_.rows = {{"Cancel", {}}, {"Remove entry", "Keep the EPUB on the SD card"}};
            break;
        case Screen::Bookmarks: {
            const auto& marks = books.at(currentBook_).bookmarks;
            list_.title = "Bookmarks";
            list_.subtitle = marks.empty() ? "No bookmarks yet." : books.at(currentBook_).title;
            list_.hint = "A Go to bookmark     X Remove     B Back";
            for (std::size_t index = 0; index < marks.size(); ++index) {
                const auto& chapter = marks[index].chapter;
                const auto slash = chapter.find_last_of('/');
                list_.rows.push_back({"Bookmark " + std::to_string(index + 1),
                                      shortenUtf8(chapter.substr(slash == chapter.npos ? 0 : slash + 1), 96)});
            }
            break;
        }
        case Screen::Settings: {
            const auto& prefs = library_.preferences();
            constexpr std::array sizes{"Small", "Medium", "Large"};
            constexpr std::array margins{"Narrow", "Standard", "Wide"};
            constexpr std::array spacing{"Compact", "Standard", "Loose"};
            list_.title = "Reading settings";
            list_.hint = "Left/Right Change     A Next value     B Back";
            list_.showReadingPreview = true;
            list_.rows = {{"Theme", themes.at(static_cast<unsigned>(prefs.theme))},
                          {"Typeface", prefs.typeface == Typeface::System ? "System sans" :
                              view_.serifAvailable() ? "Serif" : "System sans (serif unavailable)"},
                          {"Text size", sizes.at(static_cast<unsigned>(prefs.size))},
                          {"Margins", margins.at(static_cast<unsigned>(prefs.margins))},
                          {"Line spacing", spacing.at(static_cast<unsigned>(prefs.spacing))},
                          {"Orientation", prefs.orientation == Orientation::Portrait ? "Portrait" : "Landscape"},
                          {"Reset defaults", {}}, {"About", {}}};
            break;
        }
        case Screen::Contents:
            list_.title = "Table of contents";
            list_.subtitle = shortenUtf8(reading_->title(), 192);
            for (const auto& entry : reading_->contents()) {
                const auto indent = std::min<std::size_t>(entry.depth, 5);
                list_.rows.push_back({shortenUtf8(entry.label, 160),
                                      indent ? "Level " + std::to_string(indent + 1) : ""});
            }
            break;
        case Screen::About:
            list_.title = "Poket Reader " POKET_VERSION;
            list_.subtitle = "Your library in your pocket.";
            list_.rows = {{"Back to settings", "Nintendo 3DS EPUB reader"}};
            break;
        case Screen::Home:
        case Screen::Reading:
            break;
    }
}

void Application::openDirectory(const std::string& path, bool chooseFolder) {
    auto entries = browse(path);
    if (chooseFolder) {
        entries.erase(std::remove_if(entries.begin(), entries.end(),
            [](const auto& entry) { return !entry.directory; }), entries.end());
    }
    directory_ = path;
    browser_ = std::move(entries);
    choosingFolder_ = chooseFolder;
    navigate(Screen::Browser);
}

void Application::refreshFolder() {
    try {
        folderEntries_ = browse(library_.booksFolder());
        folderAvailable_ = true;
    } catch (const std::runtime_error&) {
        folderEntries_.clear();
        folderAvailable_ = false;
    }
}

void Application::prepareCatalogPage() {
    const auto first = selected_ / shelfColumns * shelfColumns;
    if (loadedCatalogPage_ == first) return;
    std::array<std::optional<Cover>, shelfColumns> covers;
    for (std::size_t slot = 0; slot < covers.size() && first + slot < catalog_.size(); ++slot) {
        const auto index = first + slot;
        const auto& entry = catalog_[index];
        auto& row = list_.rows[index];
        std::string author;
        if (entry.savedBook) author = library_.books()[*entry.savedBook].author;
        try {
            const epub::Book book(entry.path);
            const auto& metadata = book.metadata();
            row.label = shortenUtf8(metadata.title, 192);
            if (!metadata.authors.empty()) author = shortenUtf8(metadata.authors.front(), 120);
            if (!metadata.coverPath.empty()) covers[slot] = decodeCover(book.readImage(metadata.coverPath));
        } catch (const epub::Error&) {
            // The filename and default icon remain useful for unreadable or coverless files.
        }
        row.detail = author.empty() ? "EPUB" : author;
        if (entry.savedBook) {
            const auto& saved = library_.books()[*entry.savedBook];
            if (saved.progress) row.progress = saved.percent;
        }
    }
    view_.setCatalogCovers(covers);
    loadedCatalogPage_ = first;
}

void Application::libraryAction(LibraryChoice choice) {
    switch (choice) {
        case LibraryChoice::Folder:
            openDirectory(folderAvailable_ ? library_.booksFolder() : std::string(sdRoot), true);
            break;
        case LibraryChoice::Browse: openDirectory(std::string(sdRoot), false); break;
        case LibraryChoice::Refresh:
            refreshFolder();
            navigate(Screen::Library);
            notice_ = folderAvailable_ ? nullptr : "Folder unavailable. Choose a folder.";
            break;
        case LibraryChoice::Settings: navigate(Screen::Settings); break;
        case LibraryChoice::Read:
            if (!catalog_.empty()) activate();
            break;
        case LibraryChoice::PreviousPage:
            if (selected_ >= shelfColumns) selected_ -= shelfColumns;
            break;
        case LibraryChoice::NextPage:
            if (selected_ / shelfColumns + 1 < (catalog_.size() + shelfColumns - 1) / shelfColumns) {
                selected_ = std::min(selected_ + shelfColumns, catalog_.size() - 1);
            }
            break;
        case LibraryChoice::Details:
            if (catalog_.empty()) return;
            const auto entry = catalog_.at(selected_);
            if (entry.savedBook) {
                openDetails(*entry.savedBook);
            } else {
                const epub::Book book(entry.path);
                const auto index = library_.add(entry.path, book.metadata());
                persist();
                openDetails(index, &book);
            }
            break;
    }
}

void Application::loadCover(std::size_t index, const epub::Book* imported) {
    view_.setCover(std::nullopt);
    try {
        std::unique_ptr<epub::Book> opened;
        if (!imported) {
            opened = std::make_unique<epub::Book>(library_.books().at(index).path);
            imported = opened.get();
        }
        if (!imported->metadata().coverPath.empty()) {
            view_.setCover(decodeCover(imported->readImage(imported->metadata().coverPath)));
        }
    } catch (const epub::Error& error) {
        std::fprintf(stderr, "[Poket Reader] Cover: %s\n", error.what());
    }
}

void Application::openDetails(std::size_t index, const epub::Book* imported) {
    currentBook_ = index;
    folderBookDetails_ = std::any_of(folderEntries_.begin(), folderEntries_.end(), [this, index](const auto& entry) {
        return !entry.directory && library_.find(entry.path) == index;
    });
    navigate(Screen::Details);
    loadCover(index, imported);
}

void Application::openBook(std::size_t index, const reader::Location* bookmark,
                           std::unique_ptr<reader::Session> session) {
    const auto& entry = library_.books().at(index);
    if (!session) session = startSession(entry.path);
    const auto* target = bookmark ? bookmark : entry.progress ? &*entry.progress : nullptr;
    bool restored = true;
    try {
        if (target) restored = session->seek(*target);
    } catch (const epub::Error& error) {
        if (bookmark) throw;
        std::fprintf(stderr, "[Poket Reader] Saved chapter: %s\n", error.what());
        restored = false;
    }
    if (bookmark && !restored) throw std::runtime_error("Bookmark chapter is missing");
    currentBook_ = index;
    library_.opened(index);
    reading_ = std::move(session);
    view_.setCover(std::nullopt);
    navigate(Screen::Reading);
    if (!restored) notice_ = "Saved chapter is unavailable.";
    recordProgress();
    persist();
}

std::unique_ptr<reader::Session> Application::startSession(const std::string& path) {
    const auto& prefs = library_.preferences();
    return std::make_unique<reader::Session>(path, view_.measure(prefs.typeface), readingLayout(prefs));
}

void Application::adjustSettings(int direction) {
    const auto current = library_.preferences();
    auto updated = current;
    const auto cycle = [direction](auto value, int count) {
        return static_cast<decltype(value)>((static_cast<int>(value) + direction + count) % count);
    };
    switch (selected_) {
        case 0: updated.theme = cycle(current.theme, themes.size()); break;
        case 1:
            if (!view_.serifAvailable()) {
                notice_ = "Serif font is unavailable in this package.";
                return;
            }
            updated.typeface = cycle(current.typeface, 2);
            break;
        case 2: updated.size = cycle(current.size, 3); break;
        case 3: updated.margins = cycle(current.margins, 3); break;
        case 4: updated.spacing = cycle(current.spacing, 3); break;
        case 5: updated.orientation = cycle(current.orientation, 2); break;
        case 6: updated = {}; break;
        case 7: navigate(Screen::About); return;
    }
    const auto layoutSettings = [](const Preferences& prefs) {
        return std::tie(prefs.typeface, prefs.size, prefs.margins, prefs.spacing, prefs.orientation);
    };
    const bool reflow = reading_ && layoutSettings(updated) != layoutSettings(current);
    if (reflow) {
        reading_->reflow(view_.measure(updated.typeface), readingLayout(updated));
    }
    library_.setPreferences(updated);
    view_.setPreferences(updated);
    if (reflow) recordProgress();
    updateList();
    persist();
}

void Application::activate() {
    switch (screen_) {
        case Screen::Library: {
            const auto& entry = catalog_.at(selected_);
            if (entry.savedBook) {
                openBook(*entry.savedBook);
            } else {
                auto session = startSession(entry.path);
                const auto index = library_.add(entry.path, session->metadata());
                openBook(index, nullptr, std::move(session));
            }
            break;
        }
        case Screen::Browser:
            if (choosingFolder_ && selected_ == 0) {
                library_.setBooksFolder(directory_);
                refreshFolder();
                persist();
                navigate(Screen::Library);
                notice_ = folderAvailable_ ? "Books folder saved." : "Folder unavailable.";
            } else if (selected_ == (choosingFolder_ ? 1u : 0u)) {
                back();
            } else {
                // Copy the entry before changing the directory listing.
                const auto entry = browser_.at(selected_ - (choosingFolder_ ? 2u : 1u));
                if (entry.directory) {
                    openDirectory(entry.path, choosingFolder_);
                } else {
                    if (const auto existing = library_.find(entry.path)) {
                        openDetails(*existing);
                    } else {
                        const epub::Book book(entry.path);
                        const auto index = library_.add(entry.path, book.metadata());
                        persist();
                        openDetails(index, &book);
                    }
                }
            }
            break;
        case Screen::Details:
            if (selected_ == 0) openBook(currentBook_);
            else if (selected_ == 1) navigate(Screen::Bookmarks);
            else navigate(Screen::ConfirmRemove);
            break;
        case Screen::ConfirmRemove:
            if (selected_ == 1) {
                library_.remove(currentBook_);
                persist();
                navigate(Screen::Library);
            } else {
                navigate(Screen::Details);
            }
            break;
        case Screen::Bookmarks: {
            const auto& mark = library_.books().at(currentBook_).bookmarks.at(selected_);
            if (!reading_) {
                openBook(currentBook_, &mark);
            } else {
                if (!reading_->seek(mark)) throw std::runtime_error("Bookmark chapter is missing");
                navigate(Screen::Reading);
                recordProgress();
            }
            break;
        }
        case Screen::Settings: adjustSettings(1); break;
        case Screen::Contents:
            if (reading_->seekTarget(reading_->contents().at(selected_).target)) {
                navigate(Screen::Reading);
                recordProgress();
            } else {
                notice_ = "This contents entry is unavailable.";
            }
            break;
        case Screen::About: navigate(Screen::Settings); break;
        case Screen::Home:
        case Screen::Reading:
            break;
    }
}

void Application::back() {
    switch (screen_) {
        case Screen::Library: navigate(Screen::Home); break;
        case Screen::Browser:
            if (directory_ == sdRoot) navigate(Screen::Library);
            else openDirectory(browserParent(directory_), choosingFolder_);
            break;
        case Screen::Details: {
            navigate(Screen::Library);
            const auto entry = std::find_if(catalog_.begin(), catalog_.end(), [this](const auto& item) {
                return item.savedBook == currentBook_;
            });
            if (entry != catalog_.end()) selected_ = entry - catalog_.begin();
            break;
        }
        case Screen::ConfirmRemove: navigate(Screen::Details); break;
        case Screen::Reading:
            persist();
            reading_.reset();
            navigate(Screen::Library);
            break;
        case Screen::Bookmarks: navigate(reading_ ? Screen::Reading : Screen::Details); break;
        case Screen::Settings: navigate(reading_ ? Screen::Reading : Screen::Library); break;
        case Screen::Contents: navigate(Screen::Reading); break;
        case Screen::About: navigate(Screen::Settings); break;
        case Screen::Home: break;
    }
}

void Application::recordProgress() {
    library_.record(currentBook_, reading_->location(), reading_->completionPercent(reading_->spreadEnd()));
    saveAt_ = Clock::now() + std::chrono::seconds(2);
}

void Application::persist() {
    const bool wasFailed = saveFailed_;
    saveFailed_ = !library_.save();
    if (saveFailed_) {
        if (!wasFailed) std::fprintf(stderr, "[Poket Reader] Could not save library state\n");
        saveAt_ = Clock::now() + std::chrono::seconds(5);
    } else {
        saveAt_.reset();
    }
    dirty_ = dirty_ || wasFailed != saveFailed_;
}

void Application::read(ReaderChoice choice) {
    bool changed = false;
    switch (choice) {
        case ReaderChoice::PreviousPage:
            changed = reading_->previousSpread();
            break;
        case ReaderChoice::NextPage:
            changed = reading_->nextSpread();
            break;
        case ReaderChoice::PreviousChapter: changed = reading_->previousChapter(); break;
        case ReaderChoice::NextChapter: changed = reading_->nextChapter(); break;
        case ReaderChoice::Back: back(); break;
        case ReaderChoice::Bookmarks: navigate(Screen::Bookmarks); break;
        case ReaderChoice::Settings: navigate(Screen::Settings); break;
        case ReaderChoice::Contents:
            if (!reading_->contents().empty()) navigate(Screen::Contents);
            else notice_ = "No table of contents in this book.";
            break;
        case ReaderChoice::AddBookmark:
            if (library_.addBookmark(currentBook_, reading_->location())) {
                persist();
                if (!saveFailed_) notice_ = "Bookmark saved.";
            } else {
                notice_ = "This book already has 16 bookmarks.";
            }
            break;
    }
    if (changed) {
        controlsUntil_.reset();
        recordProgress();
    }
}

void Application::report(const std::exception& error, const char* notice) {
    std::fprintf(stderr, "[Poket Reader] %s\n", error.what());
    notice_ = notice;
    dirty_ = true;
}

bool Application::draw() {
    const auto notice = saveFailed_ ? "Could not save library. Retrying." : notice_;
    if (screen_ == Screen::Home) {
        const auto* recent = recentBook_ ? &library_.books()[*recentBook_] : nullptr;
        return view_.drawHome(static_cast<HomeChoice>(selected_), recent, notice);
    }
    if (screen_ == Screen::Reading) return view_.drawReader(*reading_, controlsUntil_.has_value(), notice);
    if (screen_ == Screen::Library) {
        prepareCatalogPage();
        return view_.drawLibrary(list_, selected_, notice);
    }
    return view_.drawList(list_, selected_, notice);
}

void Application::loop() {
    std::atomic<bool> resumed{false};
    aptHookCookie hook{};
    aptHook(&hook, onAptEvent, &resumed);
    InputManager input;
    while (aptMainLoop() && !exit_) {
        input.update();
        if (input.pressed(Action::Exit)) break;

        try {
            if (screen_ == Screen::Reading) {
                const auto now = Clock::now();
                const auto hideAt = now + std::chrono::seconds(5);
                if (controlsUntil_ && now >= *controlsUntil_) {
                    controlsUntil_.reset();
                    dirty_ = true;
                }
                if (input.pressed(Action::Previous)) {
                    if (controlsUntil_) controlsUntil_.reset();
                    else controlsUntil_ = hideAt;
                    notice_ = nullptr;
                    dirty_ = true;
                } else if (const auto choice = readerChoice(input, view_, controlsUntil_.has_value())) {
                    if (controlsUntil_) controlsUntil_ = hideAt;
                    notice_ = nullptr;
                    read(*choice);
                    dirty_ = true;
                }
            } else if (screen_ == Screen::Home) {
                const auto previous = selected_;
                const auto first = static_cast<std::size_t>(recentBook_ ? HomeChoice::Continue : HomeChoice::Library);
                if (input.pressed(Action::Previous) && selected_ > first) --selected_;
                if (input.pressed(Action::Next) && selected_ < static_cast<std::size_t>(HomeChoice::Exit)) ++selected_;
                dirty_ = dirty_ || previous != selected_;
                const auto touch = input.touchPressed();
                const auto touched = touch ? MenuView::homeHitTest(*touch, recentBook_.has_value()) : std::nullopt;
                if (touched || input.pressed(Action::Select)) {
                    homeAction(touched.value_or(static_cast<HomeChoice>(selected_)));
                }
            } else if (input.pressed(Action::Back)) {
                back();
            } else {
                const auto size = list_.rows.size();
                const auto previous = selected_;
                const bool library = screen_ == Screen::Library;
                if ((input.pressed(Action::Previous) || (library && input.pressed(Action::PreviousChapter)))
                    && selected_ > 0) --selected_;
                if ((input.pressed(Action::Next) || (library && input.pressed(Action::NextChapter)))
                    && selected_ + 1 < size) ++selected_;
                dirty_ = dirty_ || previous != selected_;
                const auto touch = input.touchPressed();
                std::optional<LibraryChoice> libraryCommand;
                if (library) {
                    if (touch) libraryCommand = MenuView::libraryHitTest(*touch);
                    else if (input.pressed(Action::Settings)) libraryCommand = LibraryChoice::Folder;
                    else if (input.pressed(Action::Bookmarks)) libraryCommand = LibraryChoice::Settings;
                    else if (input.pressed(Action::AddBookmark)) libraryCommand = LibraryChoice::Refresh;
                    else if (input.pressed(Action::PreviousPage)) libraryCommand = LibraryChoice::PreviousPage;
                    else if (input.pressed(Action::NextPage)) libraryCommand = LibraryChoice::NextPage;
                }
                std::optional<std::size_t> index;
                if (touch) {
                    if (library) index = MenuView::shelfHitTest(*touch, selected_, size);
                    else index = MenuView::listHitTest(*touch, selected_, size);
                }
                if (libraryCommand) {
                    notice_ = nullptr;
                    dirty_ = true;
                    libraryAction(*libraryCommand);
                } else if (library && index) {
                    selected_ = *index;
                    notice_ = nullptr;
                    dirty_ = true;
                } else if (index || (size > 0 && input.pressed(Action::Select))) {
                    if (index) selected_ = *index;
                    notice_ = nullptr;
                    dirty_ = true;
                    activate();
                } else if (screen_ == Screen::Settings && selected_ < 6 &&
                           (input.pressed(Action::PreviousChapter) || input.pressed(Action::NextChapter))) {
                    notice_ = nullptr;
                    dirty_ = true;
                    adjustSettings(input.pressed(Action::PreviousChapter) ? -1 : 1);
                } else if (screen_ == Screen::Bookmarks && size > 0 && input.pressed(Action::Remove)) {
                    library_.removeBookmark(currentBook_, selected_);
                    selected_ = size > 1 ? std::min(selected_, size - 2) : 0;
                    updateList();
                    persist();
                    dirty_ = true;
                }
            }
        } catch (const std::exception& error) {
            report(error, screen_ == Screen::Reading ? "Could not load that chapter."
                         : "Could not complete this action.");
        }

        if (saveAt_ && Clock::now() >= *saveAt_) persist();
        dirty_ = resumed.exchange(false) || dirty_;
        if (dirty_) dirty_ = !draw();
        gspWaitForVBlank();
    }
    aptUnhook(&hook);
    persist();
}

} // namespace

int run() {
    initializeLogging();
    MenuView view;
    if (const char* error = view.error()) {
        std::fprintf(stderr, "[Poket Reader] %s\n", error);
        return 1;
    }
    const auto storage = std::string(appDirectory) + "/data";
    int storageError = prepareStorage();
    if (!storageError) storageError = ensureDirectory(storage.c_str());
    if (storageError) logError("Preparing SD storage", storageError);
    Application app(view, storage, storageError);
    app.loop();
    return 0;
}

} // namespace poket
