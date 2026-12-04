#include <poket/reader.hpp>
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

} // namespace poket::reader
