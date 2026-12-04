#include "xml.hpp"

namespace poket::epub {
namespace {

struct Style {
    bool bold = false;
    bool italic = false;
};

class Chapter {
public:
    explicit Chapter(std::string_view path) : path_(path) {}

    std::vector<Block> parse(pugi::xml_node body) {
        visit(body, {});
        if (blocks_.back().runs.empty()) blocks_.pop_back();
        return std::move(blocks_);
    }

private:
    void newBlock(unsigned heading = 0) {
        if (!blocks_.back().runs.empty()) blocks_.emplace_back();
        blocks_.back().headingLevel = heading;
        pendingSpace_ = false;
        hasInlineContent_ = false;
    }

    void addText(const char* text, Style style) {
        std::string normalized;
        for (const char* ch = text; *ch; ++ch) {
            if (isSpace(*ch)) {
                pendingSpace_ = hasInlineContent_;
                continue;
            }
            if (pendingSpace_) normalized += ' ';
            normalized += *ch;
            pendingSpace_ = false;
            hasInlineContent_ = true;
        }
        if (normalized.empty()) return;

        auto& runs = blocks_.back().runs;
        if (!runs.empty() && runs.back().kind == RunKind::Text
            && runs.back().bold == style.bold && runs.back().italic == style.italic) {
            runs.back().value += normalized;
        } else {
            runs.push_back({RunKind::Text, std::move(normalized), style.bold, style.italic});
        }
    }

    void addImage(pugi::xml_node node, Style style) {
        const char* source = node.attribute("src").value();
        if (*source) {
            try {
                auto target = resolveReference(path_, source);
                if (target.fragment.empty()) {
                    if (pendingSpace_) {
                        blocks_.back().runs.push_back({RunKind::Text, " ", style.bold, style.italic});
                    }
                    blocks_.back().runs.push_back({RunKind::Image, std::move(target.path)});
                    pendingSpace_ = false;
                    hasInlineContent_ = true;
                    return;
                }
            } catch (const Error&) {
                // Unsupported and external image references may still have useful alt text.
            }
        }
        addText(node.attribute("alt").value(), style);
    }

    void visit(pugi::xml_node node, Style style) {
        if (node.type() == pugi::node_pcdata || node.type() == pugi::node_cdata) {
            addText(node.value(), style);
            return;
        }
        if (node.type() != pugi::node_element) return;
        const auto name = localName(node.name());
        if (name == "script" || name == "style" || name == "svg" || name == "math") return;

        unsigned heading = 0;
        if (name.size() == 2 && name[0] == 'h' && name[1] >= '1' && name[1] <= '6') {
            heading = name[1] - '0';
        }
        const bool block = heading || name == "p" || name == "div" || name == "section"
            || name == "li" || name == "blockquote" || name == "article";
        if (block) newBlock(heading);

        const auto id = node.attribute("id") ? node.attribute("id") : node.attribute("xml:id");
        if (*id.value()) blocks_.back().runs.push_back({RunKind::Anchor, id.value()});

        if (name == "br") {
            blocks_.back().runs.push_back({RunKind::LineBreak, {}});
            pendingSpace_ = false;
            hasInlineContent_ = false;
            return;
        }
        if (name == "img") {
            addImage(node, style);
            return;
        }

        style.bold = style.bold || name == "b" || name == "strong";
        style.italic = style.italic || name == "i" || name == "em";
        for (auto nested : node.children()) visit(nested, style);
        if (block) newBlock();
    }

    std::string_view path_;
    std::vector<Block> blocks_{Block{}};
    bool pendingSpace_ = false;
    bool hasInlineContent_ = false;
};

} // namespace

std::vector<Block> Book::readChapter(std::size_t spineIndex) const {
    if (spineIndex >= spine_.size()) throw Error("EPUB chapter index is out of range");
    const auto& path = manifest_[spine_[spineIndex]].path;
    const Xml chapter(*archive_, path);
    const auto body = child(chapter.root(), "body");
    if (localName(chapter.root().name()) != "html" || !body) {
        throw Error("Invalid XHTML chapter: " + path);
    }
    return Chapter(path).parse(body);
}

} // namespace poket::epub
