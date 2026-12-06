#pragma once

#include <poket/preferences.hpp>
#include <cstdint>
#include <optional>

namespace poket {

inline constexpr char defaultBooksFolder[] = "sdmc:/books";

struct LibraryBook {
    std::string path;
    std::string title;
    std::string author;
    std::optional<reader::Location> progress;
    unsigned percent = 0;
    std::uint64_t recent = 0;
    std::vector<reader::Location> bookmarks;
};

class Library {
public:
    explicit Library(std::string directory);
    const std::vector<LibraryBook>& books() const { return books_; }
    const Preferences& preferences() const { return preferences_; }
    void setPreferences(Preferences preferences);
    const std::string& booksFolder() const { return booksFolder_; }
    void setBooksFolder(std::string path);
    std::optional<std::size_t> find(const std::string& path) const;
    std::optional<std::size_t> mostRecentRead() const;
    std::size_t add(const std::string& path, const epub::Metadata& metadata);
    void remove(std::size_t index);
    void opened(std::size_t index);
    void record(std::size_t index, reader::Location location, unsigned percent);
    bool addBookmark(std::size_t index, reader::Location location);
    void removeBookmark(std::size_t index, std::size_t bookmark);
    bool save();
    bool recovered() const { return recovered_; }

private:
    std::string file_;
    std::vector<LibraryBook> books_;
    Preferences preferences_;
    std::string booksFolder_ = defaultBooksFolder;
    std::uint64_t latest_ = 0;
    bool primaryValid_ = false;
    bool recovered_ = false;
    bool dirty_ = false;
};

struct BrowserEntry {
    std::string name;
    std::string path;
    bool directory;
};

struct CatalogEntry {
    std::string path;
    std::string title;
    std::optional<std::size_t> savedBook;
    bool fromFolder;
};

std::vector<CatalogEntry> buildCatalog(const Library& library, const std::vector<BrowserEntry>& folder);
std::vector<BrowserEntry> browse(const std::string& path);
std::string browserParent(const std::string& path);
std::string shortenUtf8(const std::string& text, std::size_t maxBytes);

} // namespace poket
