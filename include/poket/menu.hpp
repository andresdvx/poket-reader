#pragma once

#include <citro2d.h>
#include <poket/reader.hpp>
#include <optional>

namespace poket {

enum class Screen { Home, Library };
enum class MenuChoice { Primary, Back, Exit };
enum class ReaderChoice { PreviousPage, NextPage, PreviousChapter, NextChapter, Back };

class MenuView {
public:
    MenuView();
    ~MenuView();
    MenuView(const MenuView&) = delete;
    MenuView& operator=(const MenuView&) = delete;

    const char* error() const { return error_; }
    bool draw(Screen screen, MenuChoice focus, const char* notice);
    bool drawReader(const reader::Session& session, const char* notice);
    static float glyphAdvance(char32_t code);
    static std::optional<MenuChoice> hitTest(Screen screen, touchPosition touch);
    static std::optional<ReaderChoice> readerHitTest(touchPosition touch);

private:
    void text(const char* label, float x, float y, float scale, u32 color,
              float centerWidth = 0, float maxWidth = 0);
    void button(MenuChoice choice, MenuChoice focus, const char* label);
    void drawTop(Screen screen);
    void drawBottom(Screen screen, MenuChoice focus, const char* notice);

    bool c3dReady_ = false;
    bool c2dReady_ = false;
    C3D_RenderTarget* top_ = nullptr;
    C3D_RenderTarget* bottom_ = nullptr;
    C2D_TextBuf textBuffer_ = nullptr;
    const char* error_ = nullptr;
};

} // namespace poket
