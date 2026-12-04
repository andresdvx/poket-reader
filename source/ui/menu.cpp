#include <poket/menu.hpp>
#include <algorithm>
#include <cstdio>

namespace poket {
namespace {

struct Palette {
    u32 paper = C2D_Color32(247, 241, 226, 255);
    u32 surface = C2D_Color32(235, 226, 205, 255);
    u32 ink = C2D_Color32(42, 44, 35, 255);
    u32 muted = C2D_Color32(91, 86, 68, 255);
    u32 olive = C2D_Color32(69, 82, 49, 255);
    u32 line = C2D_Color32(193, 181, 151, 255);
    u32 warning = C2D_Color32(135, 49, 32, 255);
};

const Palette& palette(Theme theme) {
    static const Palette sepia;
    static const Palette light{
        C2D_Color32(250, 250, 246, 255), C2D_Color32(231, 235, 227, 255),
        C2D_Color32(30, 38, 30, 255), C2D_Color32(78, 88, 76, 255),
        C2D_Color32(61, 86, 61, 255), C2D_Color32(173, 185, 172, 255),
        C2D_Color32(142, 47, 36, 255)};
    static const Palette dark{
        C2D_Color32(28, 32, 29, 255), C2D_Color32(39, 45, 41, 255),
        C2D_Color32(236, 241, 230, 255), C2D_Color32(182, 194, 179, 255),
        C2D_Color32(175, 200, 155, 255), C2D_Color32(109, 127, 106, 255),
        C2D_Color32(255, 163, 145, 255)};
    if (theme == Theme::Light) return light;
    if (theme == Theme::Dark) return dark;
    return sepia;
}

struct Rect {
    int x, y, width, height;

    bool contains(touchPosition touch) const {
        return touch.px >= x && touch.px < x + width
            && touch.py >= y && touch.py < y + height;
    }
};

constexpr Rect primaryButton{24, 85, 272, 44};
constexpr Rect exitButton{24, 139, 272, 44};
constexpr Rect readerPreviousPage{24, 43, 128, 35};
constexpr Rect readerNextPage{168, 43, 128, 35};
constexpr Rect readerPreviousChapter{24, 84, 128, 35};
constexpr Rect readerNextChapter{168, 84, 128, 35};
constexpr Rect readerAddBookmark{24, 125, 128, 35};
constexpr Rect readerBookmarks{168, 125, 128, 35};
constexpr Rect readerBack{24, 166, 128, 35};
constexpr Rect readerSettings{168, 166, 128, 35};
constexpr Rect readerContents{168, 5, 128, 32};
constexpr std::size_t listRows = 4;
constexpr unsigned coverSize = 128;

Rect rowBounds(std::size_t row) {
    return {16, 40 + static_cast<int>(row) * 39, 288, 36};
}

void fill(Rect rect, u32 color) {
    C2D_DrawRectSolid(rect.x, rect.y, 0, rect.width, rect.height, color);
}

void drawBook(int x, int y, const Palette& theme) {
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
    if (R_FAILED(fontEnsureMapped()) || !C2D_Init(4096)) {
        error_ = "Citro2D or system font initialization failed";
        return;
    }
    c2dReady_ = true;
    C2D_Prepare();
    top_ = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    bottom_ = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    textBuffer_ = C2D_TextBufNew(4096);
    if (!top_ || !bottom_ || !textBuffer_) {
        error_ = "Screen or text buffer allocation failed";
        return;
    }
    romfsReady_ = R_SUCCEEDED(romfsInit());
    if (romfsReady_) serif_ = C2D_FontLoad("romfs:/fonts/reader-serif.bcfnt");
    if (serif_) C2D_FontSetFilter(serif_, GPU_LINEAR, GPU_LINEAR);
    else std::fprintf(stderr, "[Poket Reader] Could not load the bundled serif font\n");
}

MenuView::~MenuView() {
    if (c3dReady_) C3D_FrameSync();
    if (hasCoverTexture_) C3D_TexDelete(&coverTexture_);
    if (serif_) C2D_FontFree(serif_);
    if (romfsReady_) romfsExit();
    if (textBuffer_) C2D_TextBufDelete(textBuffer_);
    if (bottom_) C3D_RenderTargetDelete(bottom_);
    if (top_) C3D_RenderTargetDelete(top_);
    if (c2dReady_) C2D_Fini();
    if (c3dReady_) C3D_Fini();
    gfxExit();
}

std::optional<bool> MenuView::homeHitTest(touchPosition touch) {
    if (primaryButton.contains(touch)) return false;
    if (exitButton.contains(touch)) return true;
    return std::nullopt;
}

std::optional<std::size_t> MenuView::listHitTest(touchPosition touch, std::size_t selected, std::size_t size) {
    const auto first = selected / listRows * listRows;
    for (std::size_t row = 0; row < listRows && first + row < size; ++row) {
        if (rowBounds(row).contains(touch)) return first + row;
    }
    return std::nullopt;
}

std::optional<ReaderChoice> MenuView::readerHitTest(touchPosition touch) {
    if (readerContents.contains(touch)) return ReaderChoice::Contents;
    if (readerPreviousPage.contains(touch)) return ReaderChoice::PreviousPage;
    if (readerNextPage.contains(touch)) return ReaderChoice::NextPage;
    if (readerPreviousChapter.contains(touch)) return ReaderChoice::PreviousChapter;
    if (readerNextChapter.contains(touch)) return ReaderChoice::NextChapter;
    if (readerAddBookmark.contains(touch)) return ReaderChoice::AddBookmark;
    if (readerBookmarks.contains(touch)) return ReaderChoice::Bookmarks;
    if (readerBack.contains(touch)) return ReaderChoice::Back;
    if (readerSettings.contains(touch)) return ReaderChoice::Settings;
    return std::nullopt;
}

reader::GlyphAdvance MenuView::measure(Typeface typeface) const {
    return [this, typeface](char32_t code) { return advance(fontFor(typeface, code), code); };
}

C2D_Font MenuView::fontFor(Typeface typeface, char32_t code) const {
    if (typeface != Typeface::Serif || !serif_) return nullptr;
    const int glyph = C2D_FontGlyphIndexFromCodePoint(serif_, code);
    if (glyph < 0 || glyph == C2D_FontGetInfo(serif_)->alterCharIndex) return nullptr;
    return serif_;
}

float MenuView::advance(C2D_Font font, char32_t code) {
    const int glyph = C2D_FontGlyphIndexFromCodePoint(font, code);
    const auto* metrics = glyph >= 0 ? C2D_FontGetCharWidthInfo(font, glyph) : nullptr;
    return metrics ? metrics->charWidth : 12;
}

void MenuView::text(const char* label, float x, float y, float scale, u32 color,
                    float centerWidth, float maxWidth) {
    C2D_Text glyphs{};
    C2D_TextParse(&glyphs, textBuffer_, label);
    C2D_TextOptimize(&glyphs);
    if (centerWidth > 0 || maxWidth > 0) {
        float width = 0;
        float height = 0;
        C2D_TextGetDimensions(&glyphs, scale, scale, &width, &height);
        if (maxWidth > 0 && width > maxWidth) {
            scale *= maxWidth / width;
            width = maxWidth;
        }
        if (centerWidth > 0) x += (centerWidth - width) / 2;
    }
    C2D_DrawText(&glyphs, C2D_WithColor, x, y, 0, scale, scale, color);
}

bool MenuView::drawHome(bool exitFocused, const char* notice) {
    if (!C3D_FrameBegin(C3D_FRAME_SYNCDRAW)) return false;
    C2D_TextBufClear(textBuffer_);
    const auto& theme = palette(preferences_.theme);
    C2D_TargetClear(top_, theme.paper);
    C2D_SceneBegin(top_);
    fill({0, 0, 400, 8}, theme.olive);
    fill({32, 198, 336, 1}, theme.line);
    drawBook(168, 49, theme);

    text("POKET READER", 0, 111, 1.05f, theme.ink, 400);
    text("Your library in your pocket.", 0, 151, 0.62f, theme.muted, 400);
    text("Version " POKET_VERSION, 0, 208, 0.44f, theme.muted, 400);

    C2D_TargetClear(bottom_, theme.surface);
    C2D_SceneBegin(bottom_);
    fill({0, 0, 320, 62}, theme.paper);
    fill({0, 62, 320, 1}, theme.line);
    text("Welcome to Poket Reader!", 24, 20, 0.69f, theme.ink);
    const auto button = [this, &theme](Rect bounds, bool selected, const char* label) {
        fill(bounds, selected ? theme.olive : theme.line);
        text(label, bounds.x, bounds.y + 11, 0.62f, selected ? theme.paper : theme.ink, bounds.width);
    };
    button(primaryButton, !exitFocused, "Open library");
    button(exitButton, exitFocused, "Exit");
    if (notice) {
        text(notice, 24, 188, 0.48f, theme.warning, 0, 272);
    }
    text("A  Select     START  Exit", 0, 216, 0.44f, theme.muted, 320);
    C3D_FrameEnd(0);
    return true;
}

void MenuView::setCover(const std::optional<Cover>& cover) {
    readerImagePath_.clear();
    readerImageHeight_ = 0;
    uploadImage(cover);
}

void MenuView::uploadImage(const std::optional<Cover>& cover) {
    showCover_ = false;
    if (!cover) return;
    C3D_FrameSync();
    if (!hasCoverTexture_) {
        hasCoverTexture_ = C3D_TexInit(&coverTexture_, coverSize, coverSize, GPU_RGB565);
        if (!hasCoverTexture_) return;
        C3D_TexSetFilter(&coverTexture_, GPU_LINEAR, GPU_LINEAR);
    }
    auto* pixels = static_cast<u16*>(coverTexture_.data);
    // PICA200 texture memory uses 8x8 tiles with Morton order inside each tile.
    for (unsigned y = 0; y < coverSize; ++y) {
        for (unsigned x = 0; x < coverSize; ++x) {
            unsigned address = ((y / 8) * (coverSize / 8) + x / 8) * 64;
            for (unsigned bit = 0; bit < 3; ++bit) {
                address |= ((x >> bit) & 1) << (2 * bit);
                address |= ((y >> bit) & 1) << (2 * bit + 1);
            }
            const auto sx = x < cover->width ? x : cover->width - 1;
            const auto sy = y < cover->height ? y : cover->height - 1;
            pixels[address] = cover->pixels[sy * cover->width + sx];
        }
    }
    C3D_TexFlush(&coverTexture_);
    coverRegion_ = {static_cast<u16>(cover->width), static_cast<u16>(cover->height),
                    0, 1, cover->width / static_cast<float>(coverSize),
                    1 - cover->height / static_cast<float>(coverSize)};
    showCover_ = true;
}

void MenuView::prepareIllustration(const reader::Session& session) {
    const auto& item = session.page().illustration;
    if (!item) return;
    const auto height = static_cast<unsigned>(item->height);
    if (readerImagePath_ == item->path && readerImageHeight_ == height) return;
    readerImagePath_ = item->path;
    readerImageHeight_ = height;
    showCover_ = false;
    try {
        uploadImage(decodeIllustration(session.readImage(item->path), height));
    } catch (const epub::Error& error) {
        std::fprintf(stderr, "[Poket Reader] Illustration: %s\n", error.what());
    }
}

void MenuView::drawCover() {
    if (!showCover_) {
        drawBook(295, 85, palette(preferences_.theme));
        return;
    }
    const C2D_Image image{&coverTexture_, &coverRegion_};
    C2D_DrawImageAt(image, 327 - coverRegion_.width / 2.0f, 110 - coverRegion_.height / 2.0f, 0);
}

bool MenuView::drawList(const ListPage& page, std::size_t selected, const char* notice) {
    if (!C3D_FrameBegin(C3D_FRAME_SYNCDRAW)) return false;
    C2D_TextBufClear(textBuffer_);
    const auto& theme = palette(preferences_.theme);
    C2D_TargetClear(top_, theme.paper);
    C2D_SceneBegin(top_);
    fill({0, 0, 400, 8}, theme.olive);
    if (page.showReadingPreview) {
        text("Reading preview", 24, 10, 0.47f, theme.muted);
        fill({24, 28, 352, 1}, theme.line);
        const auto layout = readingLayout(preferences_);
        const std::vector<epub::Block> sample{{0, {{epub::RunKind::Text,
            u8"Café en la montaña. La primera luz del día cruzó la ventana y cayó sobre las páginas abiertas."}}}};
        const auto preview = reader::paginate(sample, layout, measure(preferences_.typeface));
        drawReadingText(preview.front(), layout);
    } else {
        const float width = page.showCover ? 226 : 352;
        text(page.title.c_str(), 24, 70, 0.9f, theme.ink, 0, width);
        text(page.subtitle.c_str(), 24, 115, 0.55f, theme.muted, 0, width);
        if (page.showCover) drawCover();
    }

    C2D_TargetClear(bottom_, theme.surface);
    C2D_SceneBegin(bottom_);
    const bool severalPages = page.rows.size() > listRows;
    text(page.title.c_str(), 16, 10, 0.60f, theme.ink, 0, severalPages ? 215 : 288);
    if (severalPages) {
        const auto counter = std::to_string(selected + 1) + "/" + std::to_string(page.rows.size());
        text(counter.c_str(), 239, 13, 0.43f, theme.muted, 65, 65);
    }
    const auto first = selected / listRows * listRows;
    for (std::size_t row = 0; row < listRows && first + row < page.rows.size(); ++row) {
        const auto index = first + row;
        const auto bounds = rowBounds(row);
        const bool focused = index == selected;
        fill(bounds, focused ? theme.olive : theme.paper);
        const auto& value = page.rows[index];
        const auto ink = focused ? theme.paper : theme.ink;
        const int labelY = bounds.y + (value.detail.empty() ? 9 : 2);
        text(value.label.c_str(), bounds.x + 8, labelY, 0.54f, ink, 0, bounds.width - 16);
        if (!value.detail.empty()) {
            text(value.detail.c_str(), bounds.x + 8, bounds.y + 19, 0.40f,
                 focused ? theme.paper : theme.muted, 0, bounds.width - 16);
        }
    }
    text(notice ? notice : page.hint, 16, 215, 0.44f, notice ? theme.warning : theme.muted, 0, 288);
    C3D_FrameEnd(0);
    return true;
}

void MenuView::drawReadingText(const reader::Page& page, const reader::Layout& layout) {
    const auto& theme = palette(preferences_.theme);
    for (const auto& fragment : page.fragments) {
        C3D_Mtx transform;
        const float x = (400 - layout.width) / 2 + fragment.x;
        const float y = (240 - layout.height) / 2 + fragment.y;
        if (fragment.italic) {
            C2D_ViewSave(&transform);
            C2D_ViewTranslate(x + 2, y);
            C2D_ViewShear(-0.13f, 0);
        }
        const float left = fragment.italic ? 0 : x;
        const float top = fragment.italic ? 0 : y;
        const auto drawRun = [&](C2D_Font font, const char* text, float offset) {
            C2D_Text glyphs{};
            C2D_TextFontParse(&glyphs, font, textBuffer_, text);
            C2D_TextOptimize(&glyphs);
            C2D_DrawText(&glyphs, C2D_WithColor, left + offset, top, 0,
                         fragment.scale, fragment.scale, theme.ink);
            if (fragment.bold) {
                C2D_DrawText(&glyphs, C2D_WithColor, left + offset + 0.65f, top, 0,
                             fragment.scale, fragment.scale, theme.ink);
            }
        };
        if (preferences_.typeface == Typeface::System || !serif_) {
            drawRun(nullptr, fragment.text.c_str(), 0);
        } else {
            std::string_view remaining(fragment.text);
            float offset = 0;
            std::string group;
            while (!remaining.empty()) {
                const auto first = reader::decodeUtf8(remaining);
                const auto font = fontFor(Typeface::Serif, first.code);
                const auto start = remaining.data();
                float width = 0;
                do {
                    const auto glyph = reader::decodeUtf8(remaining);
                    if (fontFor(Typeface::Serif, glyph.code) != font) break;
                    width += std::clamp(advance(font, glyph.code) * fragment.scale, 2.0f, layout.width);
                    remaining.remove_prefix(glyph.bytes);
                } while (!remaining.empty());
                group.assign(start, remaining.data() - start);
                drawRun(font, group.c_str(), offset);
                offset += width;
            }
        }
        if (fragment.italic) C2D_ViewRestore(&transform);
    }
}

bool MenuView::drawReader(const reader::Session& session, const char* notice) {
    prepareIllustration(session);
    if (!C3D_FrameBegin(C3D_FRAME_SYNCDRAW)) return false;
    C2D_TextBufClear(textBuffer_);
    const auto& theme = palette(preferences_.theme);
    C2D_TargetClear(top_, theme.paper);
    C2D_SceneBegin(top_);
    std::string title = session.title().substr(0, 44);
    if (title.size() < session.title().size()) {
        while (!title.empty() && (static_cast<unsigned char>(session.title()[title.size()])
                                   & 0xC0) == 0x80) {
            title.pop_back();
        }
        title += "...";
    }
    text(title.c_str(), 28, 8, 0.46f, theme.muted, 0, 344);
    fill({28, 28, 344, 1}, theme.line);
    drawReadingText(session.page(), session.layout());
    if (const auto& item = session.page().illustration) {
        const float top = (240 - session.layout().height) / 2 + item->y;
        if (showCover_) {
            const C2D_Image image{&coverTexture_, &coverRegion_};
            C2D_DrawImageAt(image, 200 - coverRegion_.width / 2.0f,
                            top + (item->height - coverRegion_.height) / 2, 0);
        } else {
            text("Image unavailable", 0, top + item->height / 2 - 8, 0.46f, theme.muted, 400);
        }
    }
    char progress[64];
    std::snprintf(progress, sizeof(progress), "Chapter %zu/%zu     Page %zu/%zu",
                  session.chapterIndex() + 1, session.chapterCount(),
                  session.pageIndex() + 1, session.pageCount());
    fill({28, 213, 344, 1}, theme.line);
    text(progress, 0, 219, 0.44f, theme.muted, 400);

    C2D_TargetClear(bottom_, theme.surface);
    C2D_SceneBegin(bottom_);
    text("Reading", 24, 15, 0.7f, theme.ink);
    const auto control = [this, &theme](Rect bounds, const char* label, bool enabled) {
        fill(bounds, enabled ? theme.olive : theme.line);
        text(label, bounds.x, bounds.y + 10, 0.46f, enabled ? theme.paper : theme.ink, bounds.width);
    };
    control(readerContents, "A  Contents", !session.contents().empty());
    const bool hasPreviousChapter = session.chapterIndex() > 0;
    const bool hasNextChapter = session.chapterIndex() + 1 < session.chapterCount();
    control(readerPreviousPage, "L  Previous page", hasPreviousChapter || session.pageIndex() > 0);
    control(readerNextPage, "R  Next page", hasNextChapter || session.pageIndex() + 1 < session.pageCount());
    control(readerPreviousChapter, "Previous chapter", hasPreviousChapter);
    control(readerNextChapter, "Next chapter", hasNextChapter);
    control(readerAddBookmark, "SELECT  Add mark", true);
    control(readerBookmarks, "Y  Bookmarks", true);
    control(readerBack, "B  Library", true);
    control(readerSettings, "X  Settings", true);
    text(notice ? notice : "D-pad Left/Right  Chapter     START  Exit",
         0, 206, 0.42f, notice ? theme.warning : theme.muted, 320);
    C3D_FrameEnd(0);
    return true;
}

} // namespace poket
