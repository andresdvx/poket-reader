#include <poket/reader.hpp>
#include <tuple>
#include <utility>

namespace poket::reader {

Session::Session(const std::string& path, GlyphAdvance advance, Layout layout)
    : book_(path), advance_(std::move(advance)), layout_(layout) {
    load(0);
}

void Session::load(std::size_t chapterIndex, bool lastPage) {
    auto pages = paginate(book_.readChapter(chapterIndex), layout_, advance_);
    pages_ = std::move(pages);
    chapterIndex_ = chapterIndex;
    pageIndex_ = lastPage ? pages_.size() - 1 : 0;
}

bool Session::previousPage() {
    if (pageIndex_ > 0) {
        --pageIndex_;
    } else if (chapterIndex_ > 0) {
        load(chapterIndex_ - 1, true);
    } else {
        return false;
    }
    return true;
}

bool Session::nextPage() {
    if (pageIndex_ + 1 < pages_.size()) {
        ++pageIndex_;
        return true;
    }
    return nextChapter();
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
    return {book_.manifest()[book_.spine()[chapterIndex_]].path, page().start};
}

bool Session::seek(const Location& location) {
    const auto& spine = book_.spine();
    const auto& manifest = book_.manifest();
    std::size_t chapter = chapterIndex_;
    if (manifest[spine[chapter]].path != location.chapter) {
        for (chapter = 0; chapter < spine.size(); ++chapter) {
            if (manifest[spine[chapter]].path == location.chapter) break;
        }
        if (chapter == spine.size()) return false;
        load(chapter);
    }

    const auto order = [](const Position& value) {
        return std::tie(value.block, value.run, value.byte);
    };
    pageIndex_ = 0;
    while (pageIndex_ + 1 < pages_.size()
           && order(pages_[pageIndex_ + 1].start) <= order(location.position)) {
        ++pageIndex_;
    }
    return true;
}

} // namespace poket::reader
