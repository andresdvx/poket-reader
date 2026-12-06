#pragma once

#include <citro2d.h>
#include <poket/cover.hpp>
#include <poket/preferences.hpp>
#include <array>
#include <optional>

namespace poket {

struct LibraryBook;
enum class HomeChoice { Continue, Library, Exit };

enum class ReaderChoice {
    PreviousPage, NextPage, PreviousChapter, NextChapter, Back, AddBookmark, Bookmarks, Settings, Contents
};

enum class LibraryChoice { Folder, Browse, Details, Refresh, Settings, PreviousPage, NextPage, Read };
inline constexpr std::size_t listRows = 4;
inline constexpr std::size_t shelfColumns = 3;

struct ListRow {
    std::string label;
    std::string detail;
    std::optional<unsigned> progress = std::nullopt;
};

struct ListPage {
    std::string title;
    std::string subtitle;
    std::vector<ListRow> rows;
    const char* hint = "A Select     B Back";
    bool showCover = false;
    bool showReadingPreview = false;
};

class MenuView {
public:
    MenuView();
    ~MenuView();
    MenuView(const MenuView&) = delete;
    MenuView& operator=(const MenuView&) = delete;

    const char* error() const { return error_; }
    bool drawHome(HomeChoice selected, const LibraryBook* recent, const char* notice);
    bool drawList(const ListPage& page, std::size_t selected, const char* notice);
    bool drawLibrary(const ListPage& page, std::size_t selected, const char* notice);
    bool drawReader(const reader::Session& session, bool controlsVisible, const char* notice);
    void setCover(const std::optional<Cover>& cover);
    void setCatalogCovers(const std::array<std::optional<Cover>, shelfColumns>& covers);
    void setPreferences(Preferences preferences) { preferences_ = preferences; }
    bool serifAvailable() const { return serif_ != nullptr; }
    reader::GlyphAdvance measure(Typeface typeface) const;
    static std::optional<HomeChoice> homeHitTest(touchPosition touch, bool canContinue);
    static std::optional<std::size_t> listHitTest(touchPosition touch, std::size_t selected, std::size_t size);
    std::optional<ReaderChoice> readerHitTest(touchPosition touch) const;
    static std::optional<LibraryChoice> libraryHitTest(touchPosition touch);
    static std::optional<std::size_t> shelfHitTest(touchPosition touch, std::size_t selected, std::size_t size);

private:
    struct ImageTexture {
        C3D_Tex texture{};
        Tex3DS_SubTexture region{};
        bool allocated = false;
        bool visible = false;
    };

    struct ReaderImage {
        ImageTexture image;
        std::string path;
        unsigned height = 0;
    };

    void text(const char* label, float x, float y, float scale, u32 color,
              float centerWidth = 0, float maxWidth = 0);
    void drawCover();
    void drawBookPreview(const char* heading, const std::string& title, const std::string& author,
                         std::optional<unsigned> progress, C2D_Image image);
    void prepareIllustration(const reader::Session& session, const reader::Page& page, ReaderImage& slot);
    C2D_Font fontFor(Typeface typeface, char32_t code) const;
    static float advance(C2D_Font font, char32_t code);
    void drawReadingText(const reader::Page& page, const reader::Layout& layout,
                         float left, float top, u32 ink);
    void drawReaderPage(const reader::Session& session, std::size_t pageIndex,
                        ImageTexture& illustration, int width, int height, int offset,
                        const char* footer = nullptr, bool warning = false);
    void drawReaderControls(const reader::Session& session, bool portrait, const char* notice);

    Preferences preferences_;
    bool c3dReady_ = false;
    bool c2dReady_ = false;
    C3D_RenderTarget* top_ = nullptr;
    C3D_RenderTarget* bottom_ = nullptr;
    C2D_TextBuf textBuffer_ = nullptr;
    C2D_Font serif_ = nullptr;
    bool romfsReady_ = false;
    C3D_Tex coverTexture_{};
    Tex3DS_SubTexture coverRegion_{};
    bool hasCoverTexture_ = false;
    bool showCover_ = false;
    std::array<ImageTexture, shelfColumns> catalogTextures_{};
    std::array<ReaderImage, 2> readerImages_{};
    const char* error_ = nullptr;
};

} // namespace poket
