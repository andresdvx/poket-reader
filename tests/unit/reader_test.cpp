#include <poket/reader.hpp>
#include <poket/preferences.hpp>

#include <algorithm>
#include <iostream>
#include <tuple>

using namespace poket;

namespace {

void check(bool condition, const char* description) {
    if (!condition) throw std::runtime_error(description);
}

float advance(char32_t glyph) {
    return glyph == U' ' ? 4 : 8;
}

void checkLayout() {
    const reader::Layout layout{40, 20, 1, 10, 0};
    const std::vector<epub::Block> blocks{{0, {
        {epub::RunKind::Text, u8"Café "},
        {epub::RunKind::Text, u8"añó", true},
        {epub::RunKind::LineBreak, {}},
        {epub::RunKind::Text, u8"ééééééé"},
    }}};
    const auto pages = reader::paginate(blocks, layout, advance);
    check(pages.size() == 2, "page count");
    const auto& first = pages[0].fragments;
    check(first.size() == 2 && first[0].text == u8"Café" && first[0].y == 0, "first line");
    check(first[1].text == u8"añó" && first[1].y == 10 && first[1].bold, "wrap at word");
    const auto& second = pages[1].fragments;
    check(second.size() == 2 && second[0].text == u8"ééééé" && second[1].text == u8"éé",
          "long word split between UTF-8 code points");
    check(pages[1].start.run == 3 && pages[1].start.byte == 0, "page content location");

    const auto reflowed = reader::paginate(blocks, {24, 10, 1, 10, 0}, advance);
    check(reflowed.size() == 6 && reflowed[4].start.run == 3 && reflowed[4].start.byte == 6,
          "reflow and byte location");
    check(reader::paginate({}, layout, advance).size() == 1, "empty chapter");

    const std::vector<epub::Block> styled{{0, {
        {epub::RunKind::Text, "A pre"},
        {epub::RunKind::Text, "fix", false, true},
    }}};
    const auto inlineStyle = reader::paginate(styled, {50, 20, 1, 10, 0}, advance);
    const auto& fragments = inlineStyle.front().fragments;
    check(fragments.size() == 3 && fragments[0].text == "A" && fragments[1].text == "pre"
          && fragments[2].text == "fix" && fragments[1].y == fragments[2].y
          && fragments[2].italic, "word split by inline styling");
}

void checkSession(const std::string& fixtures) {
    const auto landscape = readingLayout({});
    check(landscape.width == 264 && landscape.height == 172, "landscape page fits the lower screen");
    reader::Session session(fixtures + "/reader.epub", advance, landscape);
    check(session.chapterCount() == 2 && session.pageCount() > 1, "reader fixture spans pages");
    check(!session.previousPage() && !session.previousChapter(), "start bounds");
    check(session.nextPage() && session.pageIndex() == 1, "next page");
    const auto originalPageCount = session.pageCount();
    const auto anchor = session.location();
    const auto order = [](const reader::Position& position) {
        return std::tie(position.block, position.run, position.byte);
    };
    Preferences settings;
    settings.size = Level::High;
    settings.margins = Level::High;
    settings.spacing = Level::High;
    session.reflow(advance, readingLayout(settings));
    check(session.pageCount() > originalPageCount, "preferences repaginate the chapter");
    check(session.location().chapter == anchor.chapter &&
          order(session.location().position) == order(anchor.position) &&
          order(session.page().start) <= order(anchor.position), "reflow retains source anchor");
    session.reflow(advance, readingLayout({}));
    check(session.pageIndex() == 1 && session.pageCount() == originalPageCount,
          "repeated reflow returns to the original page");
    Preferences portraitSettings;
    portraitSettings.orientation = Orientation::Portrait;
    const auto portrait = readingLayout(portraitSettings);
    check(portrait.width == 184 && portrait.height == 252, "portrait reading area fits both screens");
    session.reflow(advance, portrait);
    check(order(session.page().start) != order(anchor.position) ||
          session.pageCount() != originalPageCount, "portrait repaginates text");
    check(session.location().chapter == anchor.chapter &&
          order(session.location().position) == order(anchor.position) &&
          order(session.page().start) <= order(anchor.position), "portrait retains source anchor");
    session.reflow(advance, readingLayout({}));
    check(session.pageIndex() == 1 && session.pageCount() == originalPageCount,
          "switching back to landscape restores the original page");
    check(session.spreadStart() == 0 && session.spreadEnd() == 1,
          "landscape reopens a restored second page in its original pair");
    check(session.nextSpread() && session.chapterIndex() == 0 && session.spreadStart() == 2,
          "landscape advances by both visible pages");
    check(session.nextChapter() && session.chapterIndex() == 1 && session.pageIndex() == 0,
          "next chapter");
    while (session.nextPage()) {}
    check(!session.nextChapter() && !session.nextPage(), "end bounds");
    check(session.seekTarget(session.contents().back().target)
          && session.chapterIndex() == 1 && session.pageIndex() == 0, "TOC jump to second chapter");
    check(!session.seekTarget({"OPS/text/second.xhtml", "missing"}) && session.pageIndex() == 0,
          "missing TOC anchor preserves position");
    check(session.previousPage() && session.chapterIndex() == 0
          && session.pageIndex() + 1 == session.pageCount(), "previous page across chapter");
    check(session.nextPage() && session.chapterIndex() == 1 && session.pageIndex() == 0,
          "next page across chapter");
    check(session.previousChapter() && session.chapterIndex() == 0 && session.pageIndex() == 0,
          "previous chapter");
    do {
        if (session.page().illustration) break;
    } while (session.nextPage());
    check(session.page().illustration && session.page().illustration->path == "OPS/art/cover.png"
          && session.page().illustration->y + session.page().illustration->height <= session.layout().height,
          "chapter image occupies a bounded slot");

    reader::Session corrupt(fixtures + "/bad-second.epub", advance);
    try {
        corrupt.nextChapter();
        throw std::runtime_error("bad chapter accepted");
    } catch (const epub::Error&) {
        check(corrupt.chapterIndex() == 0 && corrupt.pageIndex() == 0
              && !corrupt.page().fragments.empty(), "failed chapter keeps current page");
    }
}

void checkSpreads(const std::string& fixtures) {
    const reader::Layout layout{104, 60, 1, 10, 3};
    reader::Session session(fixtures + "/reader.epub", advance, layout);
    check(session.pageCount() > 3 && session.spreadStart() == 0 && session.spreadEnd() == 1,
          "first two pages form a spread");
    check(!session.previousSpread(), "first spread has no predecessor");

    auto target = session.location();
    target.position = session.pageAt(1).start;
    check(session.seek(target) && session.pageIndex() == 1 && session.spreadStart() == 0,
          "restoring a right page keeps it in the visible spread");
    check(session.nextSpread() && session.spreadStart() == 2 && session.spreadEnd() == 3,
          "next spread starts after both visible pages");
    check(session.previousSpread() && session.pageIndex() == 0, "previous spread returns to first page");

    const auto firstChapterCount = session.pageCount();
    for (std::size_t i = 0; i < firstChapterCount; i += 2) {
        check(session.chapterIndex() == 0 && session.spreadStart() == i &&
              session.spreadEnd() == std::min(i + 1, firstChapterCount - 1), "no skipped pages");
        check(session.nextSpread(), "next spread is available");
    }
    check(session.chapterIndex() == 1 && session.spreadStart() == 0, "advance to next chapter");
    check(session.previousSpread() && session.chapterIndex() == 0 &&
          session.spreadStart() == (firstChapterCount - 1) / 2 * 2, "return to previous chapter's last spread");
    while (session.nextSpread()) {}
    check(session.spreadEnd() + 1 == session.pageCount() &&
          session.completionPercent(session.spreadEnd()) == 100, "last visible page completes the book");

    reader::Session corrupt(fixtures + "/bad-second.epub", advance, layout);
    while (corrupt.spreadEnd() + 1 < corrupt.pageCount()) corrupt.nextSpread();
    const auto last = corrupt.pageIndex();
    try {
        corrupt.nextSpread();
        throw std::runtime_error("bad chapter accepted");
    } catch (const epub::Error&) {
        check(corrupt.chapterIndex() == 0 && corrupt.pageIndex() == last,
              "failed chapter keeps the current spread");
    }
}

} // namespace

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    try {
        checkLayout();
        checkSession(argv[1]);
        checkSpreads(argv[1]);
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    std::cout << "Reader tests passed\n";
}
