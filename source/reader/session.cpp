#include <poket/reader.hpp>
#include <algorithm>
#include <tuple>
#include <utility>

namespace poket::reader {
namespace {

auto order(const Position& value) {
    return std::tie(value.block, value.run, value.byte);
}

std::size_t containingPage(const std::vector<Page>& pages, const Position& position) {
    const auto after = std::upper_bound(pages.begin(), pages.end(), position,
        [](const Position& key, const Page& page) { return order(key) < order(page.start); });
    return after == pages.begin() ? 0 : static_cast<std::size_t>(after - pages.begin() - 1);
}

} // namespace

Session::Session(const std::string& path, GlyphAdvance advance, Layout layout)
    : book_(path), advance_(std::move(advance)), layout_(layout) {
    load(0);
}

void Session::load(std::size_t chapterIndex, bool lastPage) {
    auto pages = paginate(book_.readChapter(chapterIndex), layout_, advance_);
    pages_ = std::move(pages);
    chapterIndex_ = chapterIndex;
    goToPage(lastPage ? pages_.size() - 1 : 0);
}

void Session::goToPage(std::size_t index) {
    pageIndex_ = index;
    anchor_ = page().start;
}

bool Session::previousPage() {
    if (pageIndex_ > 0) {
        goToPage(pageIndex_ - 1);
    } else if (chapterIndex_ > 0) {
        load(chapterIndex_ - 1, true);
    } else {
        return false;
    }
    return true;
}

bool Session::nextPage() {
    if (pageIndex_ + 1 < pages_.size()) {
        goToPage(pageIndex_ + 1);
        return true;
    }
    return nextChapter();
}

std::size_t Session::spreadEnd() const {
    return std::min(spreadStart() + 1, pageCount() - 1);
}

unsigned Session::completionPercent(std::size_t visiblePage) const {
    const auto pagesRead = visiblePage + 1;
    if (chapterIndex_ + 1 == chapterCount() && pagesRead == pageCount()) return 100;
    const float progress = (chapterIndex_ + static_cast<float>(pagesRead) / pageCount()) / chapterCount();
    return std::min(99u, static_cast<unsigned>(progress * 100 + 0.5f));
}

bool Session::previousSpread() {
    if (spreadStart() >= 2) {
        goToPage(spreadStart() - 2);
    } else if (chapterIndex_ > 0) {
        load(chapterIndex_ - 1, true);
        goToPage(spreadStart());
    } else {
        return false;
    }
    return true;
}

bool Session::nextSpread() {
    if (spreadEnd() + 1 == pageCount()) return nextChapter();
    goToPage(spreadEnd() + 1);
    return true;
}

bool Session::previousChapter() {
    if (chapterIndex_ == 0) return false;
    load(chapterIndex_ - 1);
    return true;
}

bool Session::nextChapter() {
    if (chapterIndex_ + 1 == chapterCount()) return false;
    load(chapterIndex_ + 1);
    return true;
}

Location Session::location() const {
    return {book_.manifest()[book_.spine()[chapterIndex_]].path, anchor_};
}

std::optional<std::size_t> Session::findChapter(std::string_view path) const {
    const auto& spine = book_.spine();
    const auto& manifest = book_.manifest();
    if (manifest[spine[chapterIndex_]].path == path) return chapterIndex_;
    for (std::size_t chapter = 0; chapter < spine.size(); ++chapter) {
        if (manifest[spine[chapter]].path == path) return chapter;
    }
    return std::nullopt;
}

bool Session::seek(const Location& location) {
    const auto chapter = findChapter(location.chapter);
    if (!chapter) return false;
    if (*chapter != chapterIndex_) load(*chapter);
    pageIndex_ = containingPage(pages_, location.position);
    anchor_ = location.position;
    return true;
}

bool Session::seekTarget(const epub::Target& target) {
    const auto chapterIndex = findChapter(target.path);
    if (!chapterIndex) return false;
    if (target.fragment.empty()) {
        load(*chapterIndex);
        return true;
    }

    const auto chapter = book_.readChapter(*chapterIndex);
    std::optional<Position> position;
    bool visible = false;
    for (std::size_t block = 0; block < chapter.size() && !visible; ++block) {
        const auto& runs = chapter[block].runs;
        for (std::size_t run = 0; run < runs.size(); ++run) {
            const auto& item = runs[run];
            if (item.kind == epub::RunKind::Anchor) {
                if (!position && item.value == target.fragment) position = Position{block, run, 0};
            } else if (position) {
                const auto byte = item.kind == epub::RunKind::Text
                    ? item.value.find_first_not_of(" \t\r\n") : 0;
                if (byte == std::string::npos) continue;
                position = Position{block, run, byte};
                visible = true;
                break;
            }
        }
    }
    if (!position) return false;
    auto pages = paginate(chapter, layout_, advance_);
    const auto index = containingPage(pages, *position);
    pages_ = std::move(pages);
    chapterIndex_ = *chapterIndex;
    pageIndex_ = index;
    anchor_ = *position;
    return true;
}

void Session::reflow(GlyphAdvance advance, Layout layout) {
    auto pages = paginate(book_.readChapter(chapterIndex_), layout, advance);
    pageIndex_ = containingPage(pages, anchor_);
    pages_ = std::move(pages);
    advance_ = std::move(advance);
    layout_ = layout;
}

} // namespace poket::reader
