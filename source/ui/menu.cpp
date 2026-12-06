#include <poket/menu.hpp>
#include <poket/library.hpp>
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
    static const Palette paper{
        C2D_Color32(230, 230, 230, 255), C2D_Color32(211, 211, 211, 255),
        C2D_Color32(24, 24, 24, 255), C2D_Color32(66, 66, 66, 255),
        C2D_Color32(52, 52, 52, 255), C2D_Color32(165, 165, 165, 255),
        C2D_Color32(38, 38, 38, 255)};
    if (theme == Theme::Light) return light;
    if (theme == Theme::Dark) return dark;
    if (theme == Theme::Paper) return paper;
    return sepia;
}

Palette readerPalette(Theme theme) {
    auto colors = palette(theme);
    if (theme == Theme::Sepia) {
        colors.paper = C2D_Color32(238, 227, 201, 255);
        colors.ink = C2D_Color32(57, 53, 46, 255);
    }
    return colors;
}

const Palette& shelfPalette(Theme theme) {
    static const Palette shelf{
        C2D_Color32(239, 243, 239, 255), C2D_Color32(220, 231, 228, 255),
        C2D_Color32(25, 45, 50, 255), C2D_Color32(64, 93, 97, 255),
        C2D_Color32(33, 91, 98, 255), C2D_Color32(181, 204, 200, 255),
        C2D_Color32(142, 47, 36, 255)};
    if (theme == Theme::Dark || theme == Theme::Paper) return palette(theme);
    return shelf;
}

struct Rect {
    int x, y, width, height;

    bool contains(touchPosition touch) const {
        return touch.px >= x && touch.px < x + width
            && touch.py >= y && touch.py < y + height;
    }
};

constexpr std::array homeChoices{HomeChoice::Continue, HomeChoice::Library, HomeChoice::Exit};
constexpr std::array homeLabels{"Continue reading", "Open library", "Exit"};

Rect homeButton(std::size_t index, bool canContinue) {
    if (canContinue) return {24, 61 + static_cast<int>(index) * 45, 272, 37};
    return {24, 85 + static_cast<int>(index - 1) * 54, 272, 44};
}
constexpr int readerTopWidth = 400;
constexpr int readerTouchWidth = 320;
constexpr int readerScreenHeight = 240;

struct ReaderControl {
    ReaderChoice choice;
    const char* label;
};

constexpr std::array readerControls{
    ReaderControl{ReaderChoice::Contents, "Contents"},
    ReaderControl{ReaderChoice::AddBookmark, "Add bookmark"},
    ReaderControl{ReaderChoice::Settings, "Aa  Settings"},
    ReaderControl{ReaderChoice::Back, "Library"},
    ReaderControl{ReaderChoice::Bookmarks, "Bookmarks"},
    ReaderControl{ReaderChoice::PreviousPage, "L  Previous page"},
    ReaderControl{ReaderChoice::NextPage, "R  Next page"},
    ReaderControl{ReaderChoice::PreviousChapter, "Previous chapter"},
    ReaderControl{ReaderChoice::NextChapter, "Next chapter"}
};

Rect readerControlBounds(std::size_t index, bool portrait) {
    const int columns = portrait ? 2 : 3;
    const int panelWidth = portrait ? readerScreenHeight : readerTouchWidth;
    constexpr int gap = 8;
    const int width = (panelWidth - 40 - (columns - 1) * gap) / columns;
    const int slot = static_cast<int>(index);
    return {20 + slot % columns * (width + gap),
            (portrait ? 118 : 106) + slot / columns * 34, width, 28};
}

void rotateReaderView(int screenWidth) {
    // A clockwise draw transform puts the upper screen on the left when held vertically.
    C2D_ViewReset();
    C2D_ViewTranslate(screenWidth, 0);
    C2D_ViewRotateDegrees(90);
}

constexpr unsigned coverSize = 128;
constexpr Rect libraryPrevious{184, 5, 31, 28};
constexpr Rect libraryNext{273, 5, 31, 28};
constexpr Rect shelfRead{16, 163, 288, 31};
constexpr std::array libraryButtons{
    LibraryChoice::Folder, LibraryChoice::Browse, LibraryChoice::Details,
    LibraryChoice::Refresh, LibraryChoice::Settings
};
constexpr std::array libraryLabels{"Folder", "Browse", "Details", "Refresh", "Settings"};

Rect libraryButton(std::size_t index) {
    return {16 + static_cast<int>(index) * 58, 200, 56, 25};
}

Rect shelfTile(std::size_t index) {
    return {16 + static_cast<int>(index) * 98, 38, 92, 118};
}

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

void drawCoverPlaceholder(Rect bounds, const Palette& theme) {
    const int height = bounds.height - 8;
    const int width = std::min(bounds.width - 8, height * 2 / 3);
    const int x = bounds.x + (bounds.width - width) / 2;
    const int y = bounds.y + 4;
    fill({x, y, width, height}, theme.line);
    fill({x, y, 4, height}, theme.olive);
    fill({x + 10, y + height / 3, width - 18, 2}, theme.olive);
    fill({x + 10, y + height / 3 + 7, width / 2, 2}, theme.olive);
}

} // namespace

MenuView::MenuView() {
    gfxInitDefault();
    if (!C3D_Init(C3D_DEFAULT_CMDBUF_SIZE)) {
        error_ = "Citro3D initialization failed";
        return;
    }
    c3dReady_ = true;
    // Both portrait pages share the frame's vertex buffer, and bold glyphs draw twice.
    if (R_FAILED(fontEnsureMapped()) || !C2D_Init(8192)) {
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
    for (auto& slot : catalogTextures_) {
        if (slot.allocated) C3D_TexDelete(&slot.texture);
    }
    for (auto& slot : readerImages_) {
        if (slot.image.allocated) C3D_TexDelete(&slot.image.texture);
    }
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

std::optional<HomeChoice> MenuView::homeHitTest(touchPosition touch, bool canContinue) {
    for (std::size_t index = canContinue ? 0 : 1; index < homeChoices.size(); ++index) {
        if (homeButton(index, canContinue).contains(touch)) return homeChoices[index];
    }
    return std::nullopt;
}

std::optional<std::size_t> MenuView::listHitTest(touchPosition touch, std::size_t selected, std::size_t size) {
    const auto first = selected / listRows * listRows;
    for (std::size_t row = 0; row < listRows && first + row < size; ++row) {
        if (rowBounds(row).contains(touch)) return first + row;
    }
    return std::nullopt;
}

std::optional<LibraryChoice> MenuView::libraryHitTest(touchPosition touch) {
    if (libraryPrevious.contains(touch)) return LibraryChoice::PreviousPage;
    if (libraryNext.contains(touch)) return LibraryChoice::NextPage;
    if (shelfRead.contains(touch)) return LibraryChoice::Read;
    for (std::size_t i = 0; i < libraryButtons.size(); ++i) {
        if (libraryButton(i).contains(touch)) return libraryButtons[i];
    }
    return std::nullopt;
}

std::optional<std::size_t> MenuView::shelfHitTest(touchPosition touch, std::size_t selected, std::size_t size) {
    const auto first = selected / shelfColumns * shelfColumns;
    for (std::size_t slot = 0; slot < shelfColumns && first + slot < size; ++slot) {
        if (shelfTile(slot).contains(touch)) return first + slot;
    }
    return std::nullopt;
}

std::optional<ReaderChoice> MenuView::readerHitTest(touchPosition touch) const {
    const bool portrait = preferences_.orientation == Orientation::Portrait;
    if (portrait) {
        if (touch.px >= readerTouchWidth || touch.py >= readerScreenHeight) return std::nullopt;
        touch = {touch.py, static_cast<u16>(readerTouchWidth - 1 - touch.px)};
    }
    for (std::size_t index = 0; index < readerControls.size(); ++index) {
        if (readerControlBounds(index, portrait).contains(touch)) return readerControls[index].choice;
    }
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

bool MenuView::drawHome(HomeChoice selected, const LibraryBook* recent, const char* notice) {
    if (!C3D_FrameBegin(C3D_FRAME_SYNCDRAW)) return false;
    C2D_TextBufClear(textBuffer_);
    const auto& theme = recent ? shelfPalette(preferences_.theme) : palette(preferences_.theme);
    C2D_TargetClear(top_, theme.paper);
    C2D_SceneBegin(top_);
    fill({0, 0, 400, 8}, theme.olive);
    if (recent) {
        text("POKET READER", 22, 20, 0.48f, theme.muted);
        fill({22, 41, 356, 1}, theme.line);
        const C2D_Image image = showCover_ ? C2D_Image{&coverTexture_, &coverRegion_} : C2D_Image{};
        drawBookPreview("LAST READ", recent->title, recent->author, recent->percent, image);
    } else {
        drawBook(168, 49, theme);
        text("POKET READER", 0, 111, 1.05f, theme.ink, 400);
        text("Your library in your pocket.", 0, 151, 0.62f, theme.muted, 400);
    }
    fill({32, 198, 336, 1}, theme.line);
    text("Version " POKET_VERSION, 0, 208, 0.44f, theme.muted, 400);

    C2D_TargetClear(bottom_, theme.surface);
    C2D_SceneBegin(bottom_);
    const int headerHeight = recent ? 47 : 62;
    fill({0, 0, 320, headerHeight}, theme.paper);
    fill({0, headerHeight, 320, 1}, theme.line);
    text(recent ? "Home" : "Welcome to Poket Reader!", 24, recent ? 13 : 20, 0.69f, theme.ink);
    for (std::size_t index = recent ? 0 : 1; index < homeChoices.size(); ++index) {
        const auto bounds = homeButton(index, recent != nullptr);
        const bool focused = selected == homeChoices[index];
        fill(bounds, focused ? theme.olive : theme.paper);
        text(homeLabels[index], bounds.x, bounds.y + (recent ? 8 : 11), 0.60f,
             focused ? theme.paper : theme.ink, bounds.width);
    }
    if (notice) {
        text(notice, 24, recent ? 193 : 188, 0.48f, theme.warning, 0, 272);
    }
    text("A  Select     START  Exit", 0, 216, 0.44f, theme.muted, 320);
    C3D_FrameEnd(0);
    return true;
}

namespace {

bool uploadCover(const std::optional<Cover>& cover, C3D_Tex& texture,
                 Tex3DS_SubTexture& region, bool& allocated) {
    if (!cover) return false;
    if (!allocated) {
        allocated = C3D_TexInit(&texture, coverSize, coverSize, GPU_RGB565);
        if (!allocated) return false;
        C3D_TexSetFilter(&texture, GPU_LINEAR, GPU_LINEAR);
    }
    auto* pixels = static_cast<u16*>(texture.data);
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
    C3D_TexFlush(&texture);
    region = {static_cast<u16>(cover->width), static_cast<u16>(cover->height),
                    0, 1, cover->width / static_cast<float>(coverSize),
                    1 - cover->height / static_cast<float>(coverSize)};
    return true;
}

void drawFittedCover(C2D_Image image, Rect bounds) {
    const auto scale = std::min(static_cast<float>(bounds.width) / image.subtex->width,
                                static_cast<float>(bounds.height) / image.subtex->height);
    C2D_DrawImageAt(image, bounds.x + (bounds.width - image.subtex->width * scale) / 2,
                    bounds.y + (bounds.height - image.subtex->height * scale) / 2, 0,
                    nullptr, scale, scale);
}

} // namespace

void MenuView::setCover(const std::optional<Cover>& cover) {
    for (auto& slot : readerImages_) slot.path.clear();
    if (cover) C3D_FrameSync();
    showCover_ = uploadCover(cover, coverTexture_, coverRegion_, hasCoverTexture_);
}

void MenuView::setCatalogCovers(const std::array<std::optional<Cover>, shelfColumns>& covers) {
    C3D_FrameSync();
    for (std::size_t i = 0; i < covers.size(); ++i) {
        auto& slot = catalogTextures_[i];
        slot.visible = uploadCover(covers[i], slot.texture, slot.region, slot.allocated);
    }
}

void MenuView::prepareIllustration(const reader::Session& session, const reader::Page& page, ReaderImage& slot) {
    const auto& item = page.illustration;
    if (!item) return;
    const auto height = static_cast<unsigned>(item->height);
    if (slot.path == item->path && slot.height == height) return;
    slot.path = item->path;
    slot.height = height;
    auto& image = slot.image;
    image.visible = false;
    try {
        const auto cover = decodeIllustration(session.readImage(item->path), height);
        if (cover) C3D_FrameSync();
        image.visible = uploadCover(cover, image.texture, image.region, image.allocated);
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

void MenuView::drawBookPreview(const char* heading, const std::string& title, const std::string& author,
                              std::optional<unsigned> progress, C2D_Image image) {
    const auto& theme = shelfPalette(preferences_.theme);
    const Rect cover{28, 57, 102, 132};
    fill({22, 51, 114, 144}, theme.surface);
    if (image.tex) drawFittedCover(image, cover);
    else drawCoverPlaceholder(cover, theme);
    text(heading, 152, 57, 0.43f, theme.muted);
    text(shortenUtf8(title, 51).c_str(), 152, 82, 0.88f, theme.ink, 0, 226);
    text(author.empty() ? "EPUB" : author.c_str(), 152, 119, 0.49f, theme.muted, 0, 226);
    fill({152, 150, 188, 4}, theme.line);
    if (progress) {
        const auto percent = std::min(*progress, 100u);
        if (percent > 0) fill({152, 150, static_cast<int>(188 * percent / 100), 4}, theme.olive);
        const auto label = std::to_string(percent) + "% read";
        text(label.c_str(), 152, 165, 0.47f, theme.muted);
    } else {
        text("Ready to read", 152, 165, 0.47f, theme.muted);
    }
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
        drawReadingText(preview.front(), layout, (400 - layout.width) / 2,
                        std::max(34.0f, (240 - layout.height) / 2), readerPalette(preferences_.theme).ink);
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
    text(notice ? notice : page.hint, 16, 215, 0.44f,
         notice ? theme.warning : theme.muted, 0, 288);
    C3D_FrameEnd(0);
    return true;
}

bool MenuView::drawLibrary(const ListPage& page, std::size_t selected, const char* notice) {
    if (!C3D_FrameBegin(C3D_FRAME_SYNCDRAW)) return false;
    C2D_TextBufClear(textBuffer_);
    const auto& theme = shelfPalette(preferences_.theme);
    const auto count = (page.rows.size() + shelfColumns - 1) / shelfColumns;
    const auto current = selected / shelfColumns;
    const auto first = current * shelfColumns;
    C2D_TargetClear(top_, theme.paper);
    C2D_SceneBegin(top_);
    fill({0, 0, 400, 6}, theme.olive);
    text("POKET READER", 22, 20, 0.48f, theme.muted);
    fill({22, 41, 356, 1}, theme.line);
    if (page.rows.empty()) {
        text("No EPUBs to show", 22, 76, 0.86f, theme.ink);
        text("Choose a folder or copy books to this one.", 22, 121, 0.53f, theme.muted);
    } else {
        const auto& book = page.rows[selected];
        auto& cover = catalogTextures_[selected % shelfColumns];
        const C2D_Image image = cover.visible ? C2D_Image{&cover.texture, &cover.region} : C2D_Image{};
        drawBookPreview("SELECTED BOOK", book.label, book.detail, book.progress, image);
    }
    fill({22, 203, 356, 1}, theme.line);
    text(page.subtitle.c_str(), 22, 214, 0.43f, theme.muted, 0, 356);

    C2D_TargetClear(bottom_, theme.surface);
    C2D_SceneBegin(bottom_);
    text(page.title.c_str(), 16, 10, 0.62f, theme.ink);
    if (count > 1) {
        const auto counter = std::to_string(current + 1) + "/" + std::to_string(count);
        fill(libraryPrevious, current > 0 ? theme.olive : theme.paper);
        fill(libraryNext, current + 1 < count ? theme.olive : theme.paper);
        text("<", libraryPrevious.x, 10, 0.52f, current > 0 ? theme.paper : theme.muted, libraryPrevious.width);
        text(">", libraryNext.x, 10, 0.52f, current + 1 < count ? theme.paper : theme.muted, libraryNext.width);
        text(counter.c_str(), 215, 12, 0.45f, theme.muted, 58, 58);
    }
    for (std::size_t slot = 0; slot < shelfColumns && first + slot < page.rows.size(); ++slot) {
        const auto bounds = shelfTile(slot);
        const bool focused = first + slot == selected;
        if (focused) fill(bounds, theme.olive);
        fill({bounds.x + 2, bounds.y + 2, bounds.width - 4, bounds.height - 4}, theme.paper);
        const Rect art{bounds.x + 8, bounds.y + 7, 76, 81};
        fill(art, theme.surface);
        auto& cover = catalogTextures_[slot];
        if (cover.visible) drawFittedCover({&cover.texture, &cover.region}, art);
        else drawCoverPlaceholder(art, theme);
        const auto label = shortenUtf8(page.rows[first + slot].label, 24);
        text(label.c_str(), bounds.x + 6, bounds.y + 94, 0.46f, theme.ink, 80, 80);
    }
    if (!page.rows.empty()) {
        fill(shelfRead, theme.olive);
        const auto label = page.rows[selected].progress ? "A  Continue reading" : "A  Open book";
        text(label, shelfRead.x, shelfRead.y + 7, 0.51f, theme.paper, shelfRead.width);
    }
    for (std::size_t i = 0; i < libraryButtons.size(); ++i) {
        const auto button = libraryButton(i);
        const bool primary = page.rows.empty() && libraryButtons[i] == LibraryChoice::Folder;
        fill(button, primary ? theme.olive : theme.paper);
        text(libraryLabels[i], button.x, button.y + 6, 0.40f, primary ? theme.paper : theme.ink,
             button.width, button.width - 4);
    }
    text(notice ? notice : page.hint, 16, 229, 0.40f, notice ? theme.warning : theme.muted, 0, 288);
    C3D_FrameEnd(0);
    return true;
}

void MenuView::drawReadingText(const reader::Page& page, const reader::Layout& layout,
                               float originX, float originY, u32 ink) {
    for (const auto& fragment : page.fragments) {
        C3D_Mtx transform;
        const float x = originX + fragment.x;
        const float y = originY + fragment.y;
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
                         fragment.scale, fragment.scale, ink);
            if (fragment.bold) {
                C2D_DrawText(&glyphs, C2D_WithColor, left + offset + 0.65f, top, 0,
                             fragment.scale, fragment.scale, ink);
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

void MenuView::drawReaderPage(const reader::Session& session, std::size_t pageIndex,
                              ImageTexture& illustration, int width, int height, int offset,
                              const char* footer, bool warning) {
    const auto theme = readerPalette(preferences_.theme);
    const auto& page = session.pageAt(pageIndex);
    const auto& layout = session.layout();
    const int inset = width == readerScreenHeight ? 18 : 28;
    const auto title = shortenUtf8(session.title(), 64);
    const float pageTop = offset + (height - layout.height) / 2;
    text(title.c_str(), 0, offset + 8, 0.46f, theme.muted, width, width - 2 * inset);
    fill({inset, offset + 28, width - 2 * inset, 1}, theme.line);
    drawReadingText(page, layout, (width - layout.width) / 2, pageTop, theme.ink);
    if (const auto& item = page.illustration) {
        const float top = pageTop + item->y;
        if (illustration.visible) {
            const C2D_Image image{&illustration.texture, &illustration.region};
            C2D_DrawImageAt(image, (width - illustration.region.width) / 2.0f,
                            top + (item->height - illustration.region.height) / 2, 0);
        } else {
            text("Image unavailable", 0, top + item->height / 2 - 8, 0.46f, theme.muted, width);
        }
    }
    char counter[64];
    std::snprintf(counter, sizeof(counter), "%zu / %zu", pageIndex + 1, session.pageCount());
    const int footerY = offset + height - 21;
    if (footer) {
        text(counter, inset, footerY, 0.44f, theme.muted, 0, 86);
        text(footer, 118, footerY, 0.42f, warning ? theme.warning : theme.muted, 0, width - 118 - inset);
    } else {
        text(counter, 0, footerY, 0.44f, theme.muted, width);
    }
}

void MenuView::drawReaderControls(const reader::Session& session, bool portrait, const char* notice) {
    const auto theme = readerPalette(preferences_.theme);
    const int width = portrait ? readerScreenHeight : readerTouchWidth;
    const int inner = width - 40;
    const auto firstPage = session.spreadStart();
    const auto lastPage = session.spreadEnd();
    const auto percent = session.completionPercent(lastPage);
    const auto title = shortenUtf8(session.title(), 64);
    text("CURRENT READING", 20, 9, 0.42f, theme.muted);
    text(title.c_str(), 20, 25, 0.80f, theme.ink, 0, inner);
    const auto& authors = session.metadata().authors;
    if (!authors.empty()) {
        const auto author = shortenUtf8(authors.front(), 80);
        text(author.c_str(), 20, 48, 0.47f, theme.muted, 0, inner);
    }
    fill({20, 69, inner, 3}, theme.line);
    fill({20, 69, inner * static_cast<int>(percent) / 100, 3}, theme.olive);
    char progress[64];
    std::snprintf(progress, sizeof(progress), "%u%% complete   |   Chapter %zu / %zu",
                  percent, session.chapterIndex() + 1, session.chapterCount());
    text(progress, 20, 79, 0.43f, theme.muted, 0, inner);
    const bool hasPreviousChapter = session.chapterIndex() > 0;
    const bool hasNextChapter = session.chapterIndex() + 1 < session.chapterCount();
    for (std::size_t index = 0; index < readerControls.size(); ++index) {
        const auto& control = readerControls[index];
        const auto bounds = readerControlBounds(index, portrait);
        bool enabled = true;
        switch (control.choice) {
            case ReaderChoice::Contents: enabled = !session.contents().empty(); break;
            case ReaderChoice::PreviousPage: enabled = hasPreviousChapter || firstPage > 0; break;
            case ReaderChoice::NextPage:
                enabled = hasNextChapter || lastPage + 1 < session.pageCount();
                break;
            case ReaderChoice::PreviousChapter: enabled = hasPreviousChapter; break;
            case ReaderChoice::NextChapter: enabled = hasNextChapter; break;
            default: break;
        }
        fill(bounds, theme.line);
        fill({bounds.x + 1, bounds.y + 1, bounds.width - 2, bounds.height - 2},
             enabled ? theme.paper : theme.surface);
        text(control.label, bounds.x, bounds.y + 7, 0.46f,
             enabled ? theme.ink : theme.muted, bounds.width, bounds.width - 8);
    }
    const auto hint = portrait ? "D-pad toward hinge: hide controls" : "D-pad Up: hide controls";
    text(notice ? notice : hint, 0, portrait ? 294 : 215, 0.42f,
         notice ? theme.warning : theme.muted, width, inner);
}

bool MenuView::drawReader(const reader::Session& session, bool controlsVisible, const char* notice) {
    const bool portrait = preferences_.orientation == Orientation::Portrait;
    const auto first = session.spreadStart();
    const bool showFacingPage = !controlsVisible && session.spreadEnd() > first;
    prepareIllustration(session, session.pageAt(first), readerImages_[0]);
    if (showFacingPage) prepareIllustration(session, session.pageAt(first + 1), readerImages_[1]);

    if (!C3D_FrameBegin(C3D_FRAME_SYNCDRAW)) return false;
    C2D_TextBufClear(textBuffer_);
    const auto theme = readerPalette(preferences_.theme);
    C2D_TargetClear(top_, theme.paper);
    C2D_SceneBegin(top_);
    if (portrait) {
        rotateReaderView(readerTopWidth);
        constexpr int offset = (readerTopWidth - readerTouchWidth) / 2;
        drawReaderPage(session, first, readerImages_[0].image, readerScreenHeight, readerTouchWidth, offset);
        const char* hint = controlsVisible ? nullptr : "D-pad toward hinge: show controls";
        if (notice || hint) text(notice ? notice : hint, 0, offset + readerTouchWidth + 13, 0.42f,
             notice ? theme.warning : theme.muted, readerScreenHeight, readerScreenHeight - 32);
    } else {
        const char* footer = controlsVisible ? nullptr : (notice ? notice : "D-pad Up: show controls");
        drawReaderPage(session, first, readerImages_[0].image, readerTopWidth, readerScreenHeight,
                       0, footer, notice != nullptr);
    }

    C2D_TargetClear(bottom_, theme.paper);
    C2D_SceneBegin(bottom_);
    if (portrait) rotateReaderView(readerTouchWidth);
    if (controlsVisible) drawReaderControls(session, portrait, portrait ? nullptr : notice);
    else if (showFacingPage) {
        drawReaderPage(session, first + 1, readerImages_[1].image,
                       portrait ? readerScreenHeight : readerTouchWidth,
                       portrait ? readerTouchWidth : readerScreenHeight, 0);
    }
    if (portrait) C2D_ViewReset();
    C3D_FrameEnd(0);
    return true;
}

} // namespace poket
