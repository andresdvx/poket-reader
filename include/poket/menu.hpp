#pragma once

#include <citro2d.h>
#include <poket/cover.hpp>
#include <poket/reader.hpp>
#include <optional>

namespace poket {

enum class ReaderChoice { PreviousPage, NextPage, PreviousChapter, NextChapter, Back, AddBookmark, Bookmarks };

struct ListRow {
    std::string label;
    std::string detail;
};

struct ListPage {
    std::string title;
    std::string subtitle;
    std::vector<ListRow> rows;
    const char* hint = "A Select     B Back";
    bool showCover = false;
};

class MenuView {
public:
    MenuView();
    ~MenuView();
    MenuView(const MenuView&) = delete;
    MenuView& operator=(const MenuView&) = delete;

    const char* error() const { return error_; }
    bool drawHome(bool exitFocused, const char* notice);
    bool drawList(const ListPage& page, std::size_t selected, const char* notice);
    bool drawReader(const reader::Session& session, const char* notice);
    void setCover(const std::optional<Cover>& cover);
    static float glyphAdvance(char32_t code);
    static std::optional<bool> homeHitTest(touchPosition touch);
    static std::optional<std::size_t> listHitTest(touchPosition touch, std::size_t selected, std::size_t size);
    static std::optional<ReaderChoice> readerHitTest(touchPosition touch);

private:
    void text(const char* label, float x, float y, float scale, u32 color,
              float centerWidth = 0, float maxWidth = 0);
    void drawCover();

    bool c3dReady_ = false;
    bool c2dReady_ = false;
    C3D_RenderTarget* top_ = nullptr;
    C3D_RenderTarget* bottom_ = nullptr;
    C2D_TextBuf textBuffer_ = nullptr;
    C3D_Tex coverTexture_{};
    Tex3DS_SubTexture coverRegion_{};
    bool hasCoverTexture_ = false;
    bool showCover_ = false;
    const char* error_ = nullptr;
};

} // namespace poket
