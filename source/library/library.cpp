#include <poket/library.hpp>
#include <pugixml.hpp>

#include <algorithm>
#include <cerrno>
#include <charconv>
#include <cstdio>
#include <cstring>
#include <tuple>

namespace poket {
namespace {

constexpr std::size_t bookLimit = 2048;
constexpr std::size_t bookmarkLimit = 16;
constexpr std::size_t fileLimit = 2 * 1024 * 1024;

struct CloseFile {
    void operator()(std::FILE* file) const { std::fclose(file); }
};

bool sameSdPath(std::string_view left, std::string_view right) {
    const auto fold = [](char ch) { return ch >= 'A' && ch <= 'Z' ? ch - 'A' + 'a' : ch; };
    return std::equal(left.begin(), left.end(), right.begin(), right.end(),
                      [fold](char a, char b) { return fold(a) == fold(b); });
}

bool sdPath(std::string_view path) {
    if (path.size() > 1023 || path.substr(0, 6) != "sdmc:/") return false;
    path.remove_prefix(6);
    while (!path.empty()) {
        const auto slash = path.find('/');
        const auto part = path.substr(0, slash);
        if (part.empty() || part == "." || part == ".." || part.find_first_of("\\:") != part.npos) {
            return false;
        }
        for (const unsigned char ch : part) {
            if (ch < 32) return false;
        }
        if (slash == path.npos) return true;
        path.remove_prefix(slash + 1);
    }
    return false;
}

template<typename Number>
bool number(pugi::xml_attribute attribute, Number& value) {
    const char* begin = attribute.value();
    const char* end = begin + std::strlen(begin);
    const auto result = std::from_chars(begin, end, value);
    return result.ec == std::errc{} && result.ptr == end;
}

bool readLocation(pugi::xml_node node, reader::Location& location) {
    location.chapter = node.attribute("chapter").value();
    return !location.chapter.empty() && location.chapter.size() <= 511
        && number(node.attribute("block"), location.position.block)
        && number(node.attribute("run"), location.position.run)
        && number(node.attribute("byte"), location.position.byte)
        && location.position.block <= 12000 && location.position.run <= 12000
        && location.position.byte <= 512 * 1024;
}

template<typename Choice>
Choice readChoice(pugi::xml_node node, const char* key, Choice fallback, Choice last) {
    unsigned value = 0;
    if (number(node.attribute(key), value) && value <= static_cast<unsigned>(last)) {
        return static_cast<Choice>(value);
    }
    return fallback;
}

void writeLocation(pugi::xml_node node, const reader::Location& location) {
    node.append_attribute("chapter") = location.chapter.c_str();
    node.append_attribute("block") = static_cast<unsigned>(location.position.block);
    node.append_attribute("run") = static_cast<unsigned>(location.position.run);
    node.append_attribute("byte") = static_cast<unsigned>(location.position.byte);
}

bool readSnapshot(const std::string& path, std::vector<LibraryBook>& books, Preferences& preferences,
                  std::string& booksFolder) {
    std::unique_ptr<std::FILE, CloseFile> file(std::fopen(path.c_str(), "rb"));
    if (!file || std::fseek(file.get(), 0, SEEK_END) != 0) return false;
    const long length = std::ftell(file.get());
    if (length <= 0 || static_cast<unsigned long>(length) > fileLimit
        || std::fseek(file.get(), 0, SEEK_SET) != 0) return false;

    std::string bytes(length, '\0');
    if (std::fread(bytes.data(), 1, bytes.size(), file.get()) != bytes.size()) return false;
    if (bytes.find('\0') != std::string::npos) return false;
    pugi::xml_document document;
    if (!document.load_buffer_inplace(bytes.data(), bytes.size(), pugi::parse_default,
                                      pugi::encoding_utf8)) return false;
    const auto root = document.document_element();
    if (std::string_view(root.name()) != "library" || std::string_view(root.attribute("version").value()) != "1"
        || root.next_sibling()) return false;

    std::vector<LibraryBook> parsed;
    for (const auto node : root.children()) {
        if (std::string_view(node.name()) != "book" || parsed.size() >= bookLimit) return false;
        LibraryBook book;
        book.path = node.attribute("path").value();
        book.title = node.attribute("title").value();
        book.author = node.attribute("author").value();
        if (!sdPath(book.path) || book.title.empty() || book.title.size() > 192 || book.author.size() > 192
            || !number(node.attribute("recent"), book.recent) || book.recent > 1000000000000ULL
            || !number(node.attribute("percent"), book.percent) || book.percent > 100) return false;
        for (const auto& existing : parsed) {
            if (sameSdPath(existing.path, book.path)) return false;
        }
        for (const auto entry : node.children()) {
            reader::Location location;
            if (entry.first_child() || !readLocation(entry, location)) return false;
            const std::string_view name(entry.name());
            if (name == "progress" && !book.progress) {
                book.progress = std::move(location);
            } else if (name == "bookmark" && book.bookmarks.size() < bookmarkLimit) {
                book.bookmarks.push_back(std::move(location));
            } else {
                return false;
            }
        }
        parsed.push_back(std::move(book));
    }
    books = std::move(parsed);
    const Preferences defaults;
    preferences = {
        readChoice(root, "theme", defaults.theme, Theme::Paper),
        readChoice(root, "typeface", defaults.typeface, Typeface::Serif),
        readChoice(root, "size", defaults.size, Level::High),
        readChoice(root, "margins", defaults.margins, Level::High),
        readChoice(root, "spacing", defaults.spacing, Level::High),
        readChoice(root, "orientation", defaults.orientation, Orientation::Portrait)
    };
    const std::string_view folder = root.attribute("booksFolder").value();
    booksFolder = (folder == "sdmc:/" || sdPath(folder)) ? folder : defaultBooksFolder;
    return true;
}

class FileWriter : public pugi::xml_writer {
public:
    explicit FileWriter(std::FILE* file) : file_(file) {}
    void write(const void* bytes, std::size_t size) override {
        if (ok_) {
            ok_ = size <= fileLimit - written_ && std::fwrite(bytes, 1, size, file_) == size;
            if (ok_) written_ += size;
        }
    }
    bool ok() const { return ok_; }

private:
    std::FILE* file_;
    std::size_t written_ = 0;
    bool ok_ = true;
};

bool removeIfPresent(const std::string& path) {
    return std::remove(path.c_str()) == 0 || errno == ENOENT;
}

} // namespace

Library::Library(std::string directory) : file_(std::move(directory) + "/library.xml") {
    primaryValid_ = readSnapshot(file_, books_, preferences_, booksFolder_);
    if (!primaryValid_) {
        recovered_ = readSnapshot(file_ + ".bak", books_, preferences_, booksFolder_)
            || readSnapshot(file_ + ".tmp", books_, preferences_, booksFolder_)
            || readSnapshot(file_ + ".new", books_, preferences_, booksFolder_);
        dirty_ = recovered_;
    }
    for (const auto& book : books_) latest_ = std::max(latest_, book.recent);
}

void Library::setBooksFolder(std::string path) {
    if (path != "sdmc:/" && !sdPath(path)) throw std::invalid_argument("Invalid books folder");
    if (path == booksFolder_) return;
    booksFolder_ = std::move(path);
    dirty_ = true;
}

void Library::setPreferences(Preferences preferences) {
    preferences_ = preferences;
    dirty_ = true;
}

std::optional<std::size_t> Library::find(const std::string& path) const {
    for (std::size_t index = 0; index < books_.size(); ++index) {
        if (sameSdPath(books_[index].path, path)) return index;
    }
    return std::nullopt;
}

std::optional<std::size_t> Library::mostRecentRead() const {
    std::optional<std::size_t> latest;
    for (std::size_t index = 0; index < books_.size(); ++index) {
        const auto& book = books_[index];
        if (book.progress && book.recent > 0 && (!latest || book.recent > books_[*latest].recent)) {
            latest = index;
        }
    }
    return latest;
}

std::size_t Library::add(const std::string& path, const epub::Metadata& metadata) {
    if (const auto existing = find(path)) return *existing;
    if (!sdPath(path) || books_.size() >= bookLimit) throw std::runtime_error("Invalid path or library full");
    LibraryBook book;
    book.path = path;
    book.title = shortenUtf8(metadata.title, 192);
    if (book.title.empty()) book.title = "Untitled";
    for (const auto& author : metadata.authors) {
        if (!book.author.empty()) book.author += ", ";
        book.author += shortenUtf8(author, 192);
        if (book.author.size() >= 192) break;
    }
    book.author = shortenUtf8(book.author, 192);
    books_.push_back(std::move(book));
    dirty_ = true;
    return books_.size() - 1;
}

void Library::remove(std::size_t index) {
    books_.erase(books_.begin() + index);
    dirty_ = true;
}

void Library::opened(std::size_t index) {
    books_.at(index).recent = ++latest_;
    dirty_ = true;
}

void Library::record(std::size_t index, reader::Location location, unsigned percent) {
    auto& book = books_.at(index);
    book.progress = std::move(location);
    book.percent = std::min(percent, 100u);
    dirty_ = true;
}

bool Library::addBookmark(std::size_t index, reader::Location location) {
    auto& marks = books_.at(index).bookmarks;
    const auto key = [](const reader::Location& mark) {
        return std::tie(mark.chapter, mark.position.block, mark.position.run, mark.position.byte);
    };
    for (const auto& mark : marks) {
        if (key(mark) == key(location)) return true;
    }
    if (marks.size() >= bookmarkLimit) return false;
    marks.push_back(std::move(location));
    dirty_ = true;
    return true;
}

void Library::removeBookmark(std::size_t index, std::size_t bookmark) {
    auto& marks = books_.at(index).bookmarks;
    marks.erase(marks.begin() + bookmark);
    dirty_ = true;
}

bool Library::save() {
    if (!dirty_) return true;
    pugi::xml_document document;
    auto root = document.append_child("library");
    root.append_attribute("version") = "1";
    root.append_attribute("booksFolder") = booksFolder_.c_str();
    root.append_attribute("theme") = static_cast<unsigned>(preferences_.theme);
    root.append_attribute("typeface") = static_cast<unsigned>(preferences_.typeface);
    root.append_attribute("size") = static_cast<unsigned>(preferences_.size);
    root.append_attribute("margins") = static_cast<unsigned>(preferences_.margins);
    root.append_attribute("spacing") = static_cast<unsigned>(preferences_.spacing);
    root.append_attribute("orientation") = static_cast<unsigned>(preferences_.orientation);
    for (const auto& book : books_) {
        auto node = root.append_child("book");
        node.append_attribute("path") = book.path.c_str();
        node.append_attribute("title") = book.title.c_str();
        node.append_attribute("author") = book.author.c_str();
        node.append_attribute("recent") = static_cast<unsigned long long>(book.recent);
        node.append_attribute("percent") = book.percent;
        if (book.progress) writeLocation(node.append_child("progress"), *book.progress);
        for (const auto& mark : book.bookmarks) writeLocation(node.append_child("bookmark"), mark);
    }

    const auto temp = file_ + ".tmp";
    const auto backup = file_ + ".bak";
    // Keep a recovered staging file intact until another complete snapshot exists.
    const auto staged = file_ + ".new";
    std::FILE* file = std::fopen(staged.c_str(), "wb");
    if (!file) return false;
    FileWriter writer(file);
    document.save(writer, "", pugi::format_raw, pugi::encoding_utf8);
    const bool flushed = std::fflush(file) == 0;
    const bool closed = std::fclose(file) == 0;
    if (!writer.ok() || !flushed || !closed) return false;
    if (!removeIfPresent(temp) || std::rename(staged.c_str(), temp.c_str()) != 0) return false;

    if (primaryValid_) {
        if (!removeIfPresent(backup) || std::rename(file_.c_str(), backup.c_str()) != 0) return false;
        primaryValid_ = false;
    } else if (!removeIfPresent(file_)) {
        return false;
    }
    if (std::rename(temp.c_str(), file_.c_str()) != 0) return false;
    primaryValid_ = true;
    dirty_ = false;
    return true;
}

} // namespace poket
