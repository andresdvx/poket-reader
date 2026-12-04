#include "archive.hpp"

#include <array>

namespace poket::epub {
namespace {

constexpr std::size_t maxEntries = 4096;
constexpr std::size_t maxCompressedEntry = 8 * 1024 * 1024;

struct CloseEntry {
    void operator()(void* file) const { unzCloseCurrentFile(file); }
};

} // namespace

Archive::Archive(const std::string& filename) : handle_(unzOpen(filename.c_str())) {
    unz_global_info global{};
    if (!handle_ || unzGetGlobalInfo(handle_.get(), &global) != UNZ_OK
        || global.number_entry == 0 || global.number_entry > maxEntries
        || unzGoToFirstFile(handle_.get()) != UNZ_OK) {
        throw Error("Invalid ZIP archive or entry count");
    }

    for (uLong index = 0; index < global.number_entry; ++index) {
        Entry entry;
        std::array<char, 512> name{};
        if (unzGetCurrentFileInfo(handle_.get(), &entry.info, name.data(), name.size(),
                                  nullptr, 0, nullptr, 0) != UNZ_OK
            || entry.info.size_filename == 0 || entry.info.size_filename >= name.size()
            || unzGetFilePos(handle_.get(), &entry.position) != UNZ_OK) {
            throw Error("Invalid ZIP directory entry");
        }
        std::string path(name.data(), entry.info.size_filename);
        if (path.find('\0') != std::string::npos) {
            throw Error("Invalid ZIP filename");
        }
        if (path.back() != '/' && !entries_.emplace(std::move(path), entry).second) {
            throw Error("Duplicate ZIP filename");
        }
        if (index + 1 < global.number_entry && unzGoToNextFile(handle_.get()) != UNZ_OK) {
            throw Error("Truncated ZIP directory");
        }
    }
}

bool Archive::contains(std::string_view path) const {
    return entries_.find(path) != entries_.end();
}

std::string Archive::read(std::string_view path, std::size_t limit) {
    const auto item = entries_.find(path);
    if (item == entries_.end()) throw Error("Missing EPUB entry: " + std::string(path));

    auto& entry = item->second;
    if (entry.info.uncompressed_size > limit || entry.info.compressed_size > maxCompressedEntry
        || (entry.info.flag & 1) || (entry.info.compression_method != 0
                                   && entry.info.compression_method != Z_DEFLATED)) {
        throw Error("Unsupported or oversized ZIP entry: " + std::string(path));
    }

    const auto file = handle_.get();
    if (unzGoToFilePos(file, &entry.position) != UNZ_OK
        || unzOpenCurrentFile(file) != UNZ_OK) {
        throw Error("Cannot open ZIP entry: " + std::string(path));
    }
    std::unique_ptr<void, CloseEntry> current(file);
    std::string data(entry.info.uncompressed_size, '\0');
    for (std::size_t read = 0; read < data.size();) {
        const int count = unzReadCurrentFile(file, data.data() + read, data.size() - read);
        if (count <= 0) throw Error("Truncated ZIP entry: " + std::string(path));
        read += count;
    }
    char extra = 0;
    const int trailing = unzReadCurrentFile(file, &extra, 1);
    const int checksum = unzCloseCurrentFile(current.release());
    if (trailing != 0 || checksum != UNZ_OK) {
        throw Error("Corrupt ZIP entry: " + std::string(path));
    }
    return data;
}

} // namespace poket::epub
