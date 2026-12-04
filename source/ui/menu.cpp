#include <poket/menu.hpp>

namespace poket {
namespace {

struct Theme {
    u32 paper = C2D_Color32(247, 241, 226, 255);
    u32 surface = C2D_Color32(235, 226, 205, 255);
    u32 ink = C2D_Color32(42, 44, 35, 255);
    u32 muted = C2D_Color32(91, 86, 68, 255);
    u32 olive = C2D_Color32(69, 82, 49, 255);
    u32 line = C2D_Color32(193, 181, 151, 255);
    u32 warning = C2D_Color32(135, 49, 32, 255);
};

struct Rect {
    int x, y, width, height;

    bool contains(touchPosition touch) const {
        return touch.px >= x && touch.px < x + width
            && touch.py >= y && touch.py < y + height;
    }
};

const Theme theme;
constexpr Rect primaryButton{24, 85, 272, 44};
constexpr Rect exitButton{24, 139, 272, 44};

void fill(Rect rect, u32 color) {
    C2D_DrawRectSolid(rect.x, rect.y, 0, rect.width, rect.height, color);
}

void drawBook(int x, int y) {
    fill({x, y, 64, 48}, theme.olive);
    fill({x + 4, y + 4, 26, 39}, theme.paper);
    fill({x + 34, y + 4, 26, 39}, theme.paper);
    for (int line = 12; line <= 28; line += 8) {
        fill({x + 9, y + line, 16, 2}, theme.line);
        fill({x + 39, y + line, 16, 2}, theme.line);
    }
}

} // namespace

MenuView::MenuView() {
    gfxInitDefault();
    if (!C3D_Init(C3D_DEFAULT_CMDBUF_SIZE)) {
        error_ = "Citro3D initialization failed";
        return;
    }
    c3dReady_ = true;
    if (R_FAILED(fontEnsureMapped()) || !C2D_Init(512)) {
        error_ = "Citro2D or system font initialization failed";
        return;
    }
    c2dReady_ = true;
    C2D_Prepare();
    top_ = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    bottom_ = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    textBuffer_ = C2D_TextBufNew(512);
    if (!top_ || !bottom_ || !textBuffer_) {
        error_ = "Screen or text buffer allocation failed";
    }
}

MenuView::~MenuView() {
    if (c3dReady_) C3D_FrameSync();
    if (textBuffer_) C2D_TextBufDelete(textBuffer_);
    if (bottom_) C3D_RenderTargetDelete(bottom_);
    if (top_) C3D_RenderTargetDelete(top_);
    if (c2dReady_) C2D_Fini();
    if (c3dReady_) C3D_Fini();
    gfxExit();
}

std::optional<MenuChoice> MenuView::hitTest(touchPosition touch) {
    if (primaryButton.contains(touch)) return MenuChoice::Primary;
    if (exitButton.contains(touch)) return MenuChoice::Exit;
    return std::nullopt;
}

void MenuView::text(const char* label, float x, float y, float scale, u32 color,
                    float centerWidth) {
    C2D_Text glyphs{};
    C2D_TextParse(&glyphs, textBuffer_, label);
    C2D_TextOptimize(&glyphs);
    if (centerWidth > 0) {
        float width = 0;
        float height = 0;
        C2D_TextGetDimensions(&glyphs, scale, scale, &width, &height);
        x += (centerWidth - width) / 2;
    }
    C2D_DrawText(&glyphs, C2D_WithColor, x, y, 0, scale, scale, color);
}

void MenuView::button(MenuChoice choice, MenuChoice focus, const char* label) {
    const Rect bounds = choice == MenuChoice::Primary ? primaryButton : exitButton;
    const bool selected = choice == focus;
    fill(bounds, selected ? theme.olive : theme.line);
    fill({bounds.x + 1, bounds.y + 1, bounds.width - 2, bounds.height - 2},
         selected ? theme.olive : theme.surface);
    text(label, bounds.x, bounds.y + 11, 0.62f, selected ? theme.paper : theme.ink,
         bounds.width);
}

void MenuView::drawTop(Screen screen) {
    C2D_TargetClear(top_, theme.paper);
    C2D_SceneBegin(top_);
    fill({0, 0, 400, 8}, theme.olive);
    fill({32, 198, 336, 1}, theme.line);
    drawBook(168, 49);

    if (screen == Screen::Home) {
        text("POKET READER", 0, 111, 1.05f, theme.ink, 400);
        text("Your library in your pocket.", 0, 151, 0.62f, theme.muted, 400);
    } else {
        text("Library", 0, 111, 1.05f, theme.ink, 400);
        text("No books yet.", 0, 151, 0.62f, theme.muted, 400);
    }
    text("Version 0.0.1", 0, 208, 0.44f, theme.muted, 400);
}

void MenuView::drawBottom(Screen screen, MenuChoice focus, const char* storageWarning) {
    C2D_TargetClear(bottom_, theme.surface);
    C2D_SceneBegin(bottom_);
    fill({0, 0, 320, 62}, theme.paper);
    fill({0, 62, 320, 1}, theme.line);
    text(screen == Screen::Home ? "Welcome to Poket Reader!" : "Library",
         24, 20, 0.69f, theme.ink);
    button(MenuChoice::Primary, focus, screen == Screen::Home ? "Open library" : "Back");
    button(MenuChoice::Exit, focus, "Exit");
    if (storageWarning) {
        text(storageWarning, 24, 188, 0.48f, theme.warning);
    }
    text(screen == Screen::Home ? "A  Select     START  Exit" : "A  Select     B  Back     START  Exit",
         0, 216, 0.44f, theme.muted, 320);
}

bool MenuView::draw(Screen screen, MenuChoice focus, const char* storageWarning) {
    if (!C3D_FrameBegin(C3D_FRAME_SYNCDRAW)) return false;
    C2D_TextBufClear(textBuffer_);
    drawTop(screen);
    drawBottom(screen, focus, storageWarning);
    C3D_FrameEnd(0);
    return true;
}

} // namespace poket
