#include <poket/epub.hpp>

#include <iostream>

using namespace poket::epub;

namespace {

void check(bool condition, const char* description) {
    if (!condition) throw std::runtime_error(description);
}

template<typename Action>
void expectError(Action action, const char* description) {
    try {
        action();
    } catch (const Error&) {
        return;
    }
    throw std::runtime_error(description);
}

void checkBook(const std::string& path, std::string_view version, std::size_t contentsSize) {
    const Book book(path);
    const auto& meta = book.metadata();
    check(meta.version == version && meta.title == u8"Café & té", "title or EPUB version");
    check(meta.authors == std::vector<std::string>{u8"Inés"}, "creators");
    check(meta.language == "es" && meta.identifier == "urn:test:1", "language or identifier");
    check(meta.coverPath == "OPS/art/cover.png", "cover path");
    check(book.readImage(meta.coverPath).compare(1, 3, "PNG") == 0, "cover bytes");

    check(book.manifest().size() == 3 && book.spine().size() == 1, "manifest or spine");
    check(book.manifest().at(book.spine().front()).path == u8"OPS/text/un capítulo.xhtml", "spine path");
    const auto& toc = book.contents();
    check(toc.size() == contentsSize, "toc length");
    check(toc.front().label == u8"Capítulo uno" && toc.front().depth == 0, "toc label or depth");
    check(toc.front().target.path == u8"OPS/text/un capítulo.xhtml" &&
          toc.front().target.fragment == "inicio", "toc link");
    if (contentsSize > 1) check(toc.back().depth == 1, "nested toc depth");

    const auto chapter = book.readChapter(0);
    check(chapter.size() == 2 && chapter.front().headingLevel == 1, "XHTML blocks");
    check(chapter.front().runs.at(0).kind == RunKind::Anchor &&
          chapter.front().runs.at(0).value == "inicio", "XHTML anchor");
    check(chapter.front().runs.at(1).value == u8"Café & té", "XHTML entities or UTF-8");
    const auto& paragraph = chapter.back().runs;
    check(paragraph.at(0).value == "Una" && paragraph.at(1).bold &&
          paragraph.at(1).value == " palabra" && paragraph.at(2).italic &&
          paragraph.at(2).value == " cursiva", "XHTML inline style or spacing");
    check(paragraph.at(3).kind == RunKind::LineBreak, "XHTML line break");
    check(paragraph.back().kind == RunKind::Image &&
          paragraph.back().value == meta.coverPath, "XHTML relative image");
    expectError([&] { book.readChapter(1); }, "invalid spine index accepted");
}

} // namespace

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "Usage: epub-test <fixture-directory>\n";
        return 2;
    }
    try {
        const std::string root = std::string(argv[1]) + '/';
        checkBook(root + "epub3.epub", "3.0", 2);
        checkBook(root + "epub2.epub", "2.0", 1);
        const auto reference = resolveReference("a/b/doc.xhtml", "../text%20file.xhtml#cap%C3%ADtulo");
        check(reference.path == "a/text file.xhtml" && reference.fragment == u8"capítulo", "path decoding");
        check(resolveReference("a/doc.xhtml", "#title").path == "a/doc.xhtml", "fragment-only reference");
        for (const char* unsafe : {"../../file", "/file", "https://example.test", "a%2Fb", "a%00b"}) {
            expectError([&] { resolveReference("a/doc.xhtml", unsafe); }, "unsafe reference accepted");
        }
        for (const char* invalid : {"bad-zip", "traversal", "invalid-xml", "encrypted"}) {
            expectError([&] { Book book(root + invalid + ".epub"); }, "invalid EPUB accepted");
        }
        const Book oversized(root + "oversized.epub");
        expectError([&] { oversized.readChapter(0); }, "oversized chapter accepted");
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    std::cout << "EPUB tests passed\n";
    return 0;
}
