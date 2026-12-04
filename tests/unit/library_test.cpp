#include <poket/cover.hpp>
#include <poket/library.hpp>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>

namespace {

namespace fs = std::filesystem;
using namespace poket;

void check(bool condition, const char* description) {
    if (!condition) throw std::runtime_error(description);
}

struct TempDirectory {
    TempDirectory() {
        char pattern[] = "/tmp/poket-library-XXXXXX";
        const char* result = ::mkdtemp(pattern);
        if (!result) throw std::runtime_error("Could not create test directory");
        path = result;
    }
    ~TempDirectory() {
        std::error_code error;
        fs::remove_all(path, error);
    }
    fs::path path;
};

struct WorkingDirectory {
    explicit WorkingDirectory(const fs::path& directory) : previous(fs::current_path()) {
        fs::current_path(directory);
    }
    ~WorkingDirectory() {
        std::error_code error;
        fs::current_path(previous, error);
    }
    fs::path previous;
};

void checkLibrary(const fs::path& fixtures, const fs::path& root) {
    const auto fixture = fs::absolute(fixtures / "reader.epub");
    const WorkingDirectory workingDirectory(root);
    const std::string path = "sdmc:/books/Lectura & prueba.epub";
    fs::create_directories("sdmc:/books");
    fs::copy_file(fixture, path);
    const epub::Book epubBook(path);
    const auto cover = decodeCover(epubBook.readImage(epubBook.metadata().coverPath));
    check(cover && cover->width == 80 && cover->height == 112
          && cover->pixels.size() == 80 * 112
          && cover->pixels.front() != cover->pixels.back(), "PNG cover");
    check(!decodeCover("broken image"), "invalid cover accepted");

    const auto width = [](char32_t) { return 8.0f; };
    reader::Session session(path, width);
    check(session.nextPage() && session.pageIndex() == 1, "advance to second page");
    const auto mark = session.location();
    check(session.nextChapter(), "advance to second chapter");
    const auto progress = session.location();
    check(session.seek(mark) && session.chapterIndex() == 0 && session.pageIndex() == 1,
          "jump to a content position across chapters");
    check(!session.seek({"missing.xhtml", {}}) && session.pageIndex() == 1, "missing chapter preserves page");

    {
        Library library(root.string());
        check(library.books().empty() && library.save(), "empty library");
        const auto index = library.add(path, epubBook.metadata());
        check(index == library.add(path, epubBook.metadata()) && library.books().size() == 1,
              "duplicate import");
        check(library.find("sdmc:/BOOKS/LECTURA & PRUEBA.EPUB") == index,
              "case-insensitive SD paths");
        library.opened(index);
        library.record(index, progress, 73);
        check(library.addBookmark(index, mark) && library.addBookmark(index, mark)
              && library.books()[index].bookmarks.size() == 1, "bookmark deduplication");
        check(library.save(), "first snapshot");
        library.record(index, mark, 30);
        check(library.save(), "second snapshot");
    }
    {
        Library library(root.string());
        const auto index = library.find(path);
        check(index && library.books().at(*index).title == u8"Café & té", "reload title and path");
        const auto& book = library.books().at(*index);
        check(book.progress && book.progress->chapter == mark.chapter
              && book.progress->position.byte == mark.position.byte && book.percent == 30,
              "reload progress and position");
        check(book.bookmarks.size() == 1 && book.recent == 1, "reload bookmarks and history");
    }
    std::ofstream(root / "library.xml", std::ios::trunc) << "<library";
    {
        Library library(root.string());
        check(library.recovered() && library.books().at(0).percent == 73, "recover previous snapshot");
        check(library.save(), "write recovered snapshot");
        library.removeBookmark(0, 0);
        check(library.save(), "remove bookmark");
        library.remove(0);
        check(library.save(), "remove library entry");
    }
    check(fs::exists(path) && fs::file_size(path) == fs::file_size(fixture)
          && Library(root.string()).books().empty(), "removal preserves EPUB");

    fs::rename(root / "library.xml", root / "library.xml.tmp");
    fs::remove(root / "library.xml.bak");
    Library staged(root.string());
    check(staged.recovered() && staged.books().empty() && staged.save(), "recover staged snapshot");
}

void checkBrowser(const fs::path& root) {
    fs::create_directory(root / "books");
    std::ofstream(root / "novel.EPUB") << "";
    std::ofstream(root / "notes.txt") << "";
    const auto rows = browse(root.string());
    check(rows.size() == 2 && rows[0].directory && rows[0].name == "books"
          && !rows[1].directory && rows[1].name == "novel.EPUB", "browser filters and sorts");
    check(browserParent("sdmc:/books/fiction") == "sdmc:/books"
          && browserParent("sdmc:/books") == "sdmc:/"
          && browserParent("sdmc:/") == "sdmc:/", "browser root boundary");
}

} // namespace

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    try {
        const TempDirectory storage;
        checkLibrary(argv[1], storage.path);
        const TempDirectory browser;
        checkBrowser(browser.path);
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    std::cout << "Library tests passed\n";
}
