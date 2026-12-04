#include <poket/library.hpp>

#include <algorithm>
#include <cerrno>
#include <cctype>
#include <dirent.h>
#include <sys/stat.h>

namespace poket {
namespace {

struct CloseDirectory {
    void operator()(DIR* dir) const { closedir(dir); }
};

bool isEpub(const std::string& name) {
    if (name.size() < 5) return false;
    auto suffix = name.substr(name.size() - 5);
    for (char& ch : suffix) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return suffix == ".epub";
}

} // namespace

std::string shortenUtf8(const std::string& text, std::size_t maxBytes) {
    auto end = std::min(text.size(), maxBytes);
    while (end > 0 && end < text.size()
           && (static_cast<unsigned char>(text[end]) & 0xC0) == 0x80) --end;
    return text.substr(0, end);
}

std::vector<BrowserEntry> browse(const std::string& path) {
    std::unique_ptr<DIR, CloseDirectory> dir(opendir(path.c_str()));
    if (!dir) throw std::runtime_error("Could not open this directory");
    std::vector<BrowserEntry> entries;
    for (;;) {
        errno = 0;
        const auto* item = readdir(dir.get());
        if (!item) {
            if (errno != 0) throw std::runtime_error("Could not finish reading this directory");
            break;
        }
        std::string name = item->d_name;
        if (name == "." || name == "..") continue;
        auto fullPath = path + (path.back() == '/' ? "" : "/") + name;
        if (fullPath.size() > 1023) continue;
        struct stat entry {};
        if (stat(fullPath.c_str(), &entry) != 0) continue;
        const bool directory = S_ISDIR(entry.st_mode);
        if (!directory && !(S_ISREG(entry.st_mode) && isEpub(name))) continue;
        if (entries.size() == 2048) throw std::runtime_error("This directory has too many entries");
        entries.push_back({std::move(name), std::move(fullPath), directory});
    }
    std::sort(entries.begin(), entries.end(), [](const auto& left, const auto& right) {
        if (left.directory != right.directory) return left.directory;
        return left.name < right.name;
    });
    return entries;
}

std::string browserParent(const std::string& path) {
    constexpr std::string_view root = "sdmc:/";
    if (path.size() <= root.size()) return std::string(root);
    const auto slash = path.find_last_of('/');
    if (slash < root.size()) return std::string(root);
    return path.substr(0, slash);
}

std::vector<CatalogEntry> buildCatalog(const Library& library, const std::vector<BrowserEntry>& folder) {
    const auto& books = library.books();
    std::vector<CatalogEntry> catalog;
    std::vector<bool> inFolder(books.size());
    catalog.reserve(folder.size() + books.size());
    for (const auto& entry : folder) {
        if (entry.directory) continue;
        const auto saved = library.find(entry.path);
        if (saved) inFolder[*saved] = true;
        catalog.push_back({entry.path, saved ? books[*saved].title : entry.name.substr(0, entry.name.size() - 5),
                           saved, true});
    }
    for (std::size_t index = 0; index < books.size(); ++index) {
        if (!inFolder[index]) catalog.push_back({books[index].path, books[index].title, index, false});
    }
    std::stable_sort(catalog.begin(), catalog.end(), [&books](const auto& left, const auto& right) {
        const auto leftRecent = left.savedBook ? books[*left.savedBook].recent : 0;
        const auto rightRecent = right.savedBook ? books[*right.savedBook].recent : 0;
        return leftRecent > rightRecent;
    });
    return catalog;
}

} // namespace poket
