#pragma once

#include <poket/epub.hpp>
#include <minizip/unzip.h>
#include <map>

namespace poket::epub {

class Archive {
public:
    explicit Archive(const std::string& filename);
    bool contains(std::string_view path) const;
    std::string read(std::string_view path, std::size_t limit);

private:
    struct Entry {
        unz_file_pos position{};
        unz_file_info info{};
    };

    struct CloseArchive {
        void operator()(void* file) const { unzClose(file); }
    };

    std::unique_ptr<void, CloseArchive> handle_;
    std::map<std::string, Entry, std::less<>> entries_;
};

} // namespace poket::epub
