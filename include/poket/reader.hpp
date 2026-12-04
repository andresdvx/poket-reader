#pragma once

#include <poket/epub.hpp>
#include <functional>
#include <optional>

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

struct Illustration {
    std::string path;
    float y;
    float height;
};

struct Page {
    Position start;
    std::vector<Fragment> fragments;
    std::optional<Illustration> illustration;
};

struct Layout {
    float width = 344;
    float height = 172;
    float textScale = 0.62f;
    float lineHeight = 19;
    float paragraphGap = 5;
};

using GlyphAdvance = std::function<float(char32_t)>;

struct Character {
    char32_t code;
    std::string_view utf8;
    std::size_t bytes;
};

Character decodeUtf8(std::string_view input);

std::vector<Page> paginate(const std::vector<epub::Block>& chapter, const Layout& layout,
                           const GlyphAdvance& advance);

class Session {
public:
    Session(const std::string& path, GlyphAdvance advance, Layout layout = {});

    const std::string& title() const { return book_.metadata().title; }
    const Page& page() const { return pages_[pageIndex_]; }
    const Page& pageAt(std::size_t index) const { return pages_.at(index); }
    std::size_t pageIndex() const { return pageIndex_; }
    std::size_t pageCount() const { return pages_.size(); }
    std::size_t spreadStart() const { return pageIndex_ - pageIndex_ % 2; }
    std::size_t spreadEnd() const;
    unsigned completionPercent(std::size_t visiblePage) const;
    std::size_t chapterIndex() const { return chapterIndex_; }
    std::size_t chapterCount() const { return book_.spine().size(); }
    const epub::Metadata& metadata() const { return book_.metadata(); }
    const std::vector<epub::ContentsEntry>& contents() const { return book_.contents(); }
    std::string readImage(std::string_view path) const { return book_.readImage(path); }
    const Layout& layout() const { return layout_; }
    Location location() const;
    bool seek(const Location& location);
    bool seekTarget(const epub::Target& target);
    void reflow(GlyphAdvance advance, Layout layout);

    bool previousPage();
    bool nextPage();
    bool previousSpread();
    bool nextSpread();
    bool previousChapter();
    bool nextChapter();

private:
    void load(std::size_t chapterIndex, bool lastPage = false);
    void goToPage(std::size_t index);
    std::optional<std::size_t> findChapter(std::string_view path) const;

    epub::Book book_;
    GlyphAdvance advance_;
    Layout layout_;
    std::vector<Page> pages_;
    std::size_t chapterIndex_ = 0;
    std::size_t pageIndex_ = 0;
    Position anchor_;
};

} // namespace poket::reader
