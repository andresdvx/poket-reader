#include <poket/reader.hpp>

#include <algorithm>
#include <cmath>
#include <utility>

namespace poket::reader {

Character decodeUtf8(std::string_view input) {
    if (input.empty()) return {0, {}, 0};
    const auto first = static_cast<unsigned char>(input.front());
    if (first < 0x80) return {first, input.substr(0, 1), 1};
    const Character replacement{0xFFFD, u8"\uFFFD", 1};
    const std::size_t size = first >= 0xF0 ? 4 : first >= 0xE0 ? 3 : 2;
    if (first < 0xC2 || first > 0xF4 || size > input.size()) return replacement;
    char32_t code = first & (0x7F >> size);
    for (std::size_t i = 1; i < size; ++i) {
        const auto next = static_cast<unsigned char>(input[i]);
        if ((next & 0xC0) != 0x80) return replacement;
        code = (code << 6) | (next & 0x3F);
    }
    if ((size == 3 && code < 0x800) || (size == 4 && code < 0x10000)
        || (code >= 0xD800 && code <= 0xDFFF) || code > 0x10FFFF) return replacement;
    return {code, input.substr(0, size), size};
}

namespace {

struct Glyph {
    std::string_view text;
    Position position;
    float width;
    bool bold;
    bool italic;
};

class Paginator {
public:
    Paginator(const Layout& layout, const GlyphAdvance& advance)
        : layout_(layout), advance_(advance) {}

    std::vector<Page> build(const std::vector<epub::Block>& chapter) {
        for (std::size_t block = 0; block < chapter.size(); ++block) {
            const auto& value = chapter[block];
            const float factor = value.headingLevel ? (value.headingLevel == 1 ? 1.3f : 1.15f) : 1;
            scale_ = layout_.textScale * factor;
            lineHeight_ = std::min(layout_.height, layout_.lineHeight * factor);
            const float before = y_;
            for (std::size_t run = 0; run < value.runs.size(); ++run) {
                const auto& item = value.runs[run];
                switch (item.kind) {
                    case epub::RunKind::Anchor:
                        break;
                    case epub::RunKind::LineBreak:
                        flushWord();
                        startLine({block, run, 0});
                        endLine();
                        break;
                    case epub::RunKind::Image:
                        flushWord();
                        endLine();
                        addIllustration(item.value, {block, run, 0});
                        break;
                    case epub::RunKind::Text:
                        addText(item.value, {block, run, 0}, item.bold || value.headingLevel != 0,
                                item.italic);
                        break;
                }
            }
            const bool hadContent = lineStarted_ || !word_.empty();
            flushWord();
            endLine();
            if (hadContent || before != y_) y_ += layout_.paragraphGap;
        }
        if (pages_.empty()) pages_.push_back({});
        return std::move(pages_);
    }

private:
    float width(char32_t code) const {
        const float pixels = advance_(code) * scale_;
        return std::clamp(std::isfinite(pixels) ? pixels : 2.0f, 2.0f, layout_.width);
    }

    void addText(std::string_view text, Position position, bool bold, bool italic) {
        while (position.byte < text.size()) {
            const auto glyph = decodeUtf8(text.substr(position.byte));
            if (glyph.code == U' ' || glyph.code == U'\t' || glyph.code == U'\n'
                || glyph.code == U'\r') {
                flushWord();
                space_ = true;
            } else {
                const float advance = width(glyph.code);
                if (!word_.empty() && wordWidth_ + advance > layout_.width) {
                    flushWord();
                    endLine();
                }
                word_.push_back({glyph.utf8, position, advance, bold, italic});
                wordWidth_ += advance;
            }
            position.byte += glyph.bytes;
        }
    }

    void startLine(Position position) {
        if (lineStarted_) return;
        if (pages_.empty() || y_ + lineHeight_ > layout_.height) {
            pages_.push_back({position, {}, std::nullopt});
            y_ = 0;
        }
        lineStarted_ = true;
    }

    void addIllustration(const std::string& path, Position position) {
        const float height = std::min(106.0f, layout_.height * 0.60f);
        if (pages_.empty() || pages_.back().illustration || y_ + height > layout_.height) {
            pages_.push_back({position, {}, std::nullopt});
            y_ = 0;
        }
        pages_.back().illustration = Illustration{path, y_, height};
        y_ += height + layout_.paragraphGap;
    }

    void endLine() {
        if (lineStarted_) y_ += lineHeight_;
        lineStarted_ = false;
        x_ = 0;
        space_ = false;
    }

    void flushWord() {
        if (word_.empty()) return;
        const float gap = space_ && x_ > 0 ? width(U' ') : 0;
        if (x_ + gap + wordWidth_ > layout_.width) {
            endLine();
        } else if (gap > 0) {
            // Keep word positions independent of the font's handling of trailing spaces.
            x_ += gap;
        }
        startLine(word_.front().position);
        auto& fragments = pages_.back().fragments;
        for (std::size_t index = 0; index < word_.size(); ++index) {
            const auto& glyph = word_[index];
            if (fragments.empty() || fragments.back().y != y_
                || fragments.back().bold != glyph.bold || fragments.back().italic != glyph.italic
                || (index == 0 && x_ == 0)) {
                fragments.push_back({{}, x_, y_, scale_, glyph.bold, glyph.italic});
            } else if (index == 0 && gap > 0) {
                fragments.back().text += ' ';
            }
            fragments.back().text.append(glyph.text);
            x_ += glyph.width;
        }
        word_.clear();
        wordWidth_ = 0;
        space_ = false;
    }

    const Layout& layout_;
    const GlyphAdvance& advance_;
    std::vector<Page> pages_;
    std::vector<Glyph> word_;
    float wordWidth_ = 0;
    float scale_ = 0;
    float lineHeight_ = 0;
    float x_ = 0;
    float y_ = 0;
    bool lineStarted_ = false;
    bool space_ = false;
};

} // namespace

std::vector<Page> paginate(const std::vector<epub::Block>& chapter, const Layout& layout,
                           const GlyphAdvance& advance) {
    if (!advance || !std::isfinite(layout.width) || layout.width < 2
        || !std::isfinite(layout.height) || layout.height <= 0
        || !std::isfinite(layout.textScale) || layout.textScale <= 0
        || !std::isfinite(layout.lineHeight) || layout.lineHeight <= 0
        || !std::isfinite(layout.paragraphGap) || layout.paragraphGap < 0) {
        throw std::invalid_argument("Invalid reader layout");
    }
    return Paginator(layout, advance).build(chapter);
}

} // namespace poket::reader
