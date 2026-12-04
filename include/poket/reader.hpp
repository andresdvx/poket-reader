#pragma once

#include <poket/epub.hpp>
#include <functional>

namespace poket::reader {

struct Position {
    std::size_t block = 0;
    std::size_t run = 0;
    std::size_t byte = 0;
};

struct Location {
    std::string chapter;
    Position position;
};

struct Fragment {
    std::string text;
    float x;
    float y;
    float scale;
    bool bold;
    bool italic;
};

struct Page {
    Position start;
    std::vector<Fragment> fragments;
};

struct Layout {
    float width = 344;
    float height = 172;
    float textScale = 0.62f;
    float lineHeight = 19;
    float paragraphGap = 5;
};

using GlyphAdvance = std::function<float(char32_t)>;

std::vector<Page> paginate(const std::vector<epub::Block>& chapter, const Layout& layout,
                           const GlyphAdvance& advance);

class Session {
public:
    Session(const std::string& path, GlyphAdvance advance, Layout layout = {});

    const std::string& title() const { return book_.metadata().title; }
    const Page& page() const { return pages_[pageIndex_]; }
    std::size_t pageIndex() const { return pageIndex_; }
    std::size_t pageCount() const { return pages_.size(); }
    std::size_t chapterIndex() const { return chapterIndex_; }
    std::size_t chapterCount() const { return book_.spine().size(); }
    const epub::Metadata& metadata() const { return book_.metadata(); }
    Location location() const;
    bool seek(const Location& location);

    bool previousPage();
    bool nextPage();
    bool previousChapter();
    bool nextChapter();

private:
    void load(std::size_t chapterIndex, bool lastPage = false);

    epub::Book book_;
    GlyphAdvance advance_;
    Layout layout_;
    std::vector<Page> pages_;
    std::size_t chapterIndex_ = 0;
    std::size_t pageIndex_ = 0;
};

} // namespace poket::reader
