#pragma once

#include <cstddef>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace poket::epub {

class Error : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

struct Target {
    std::string path;
    std::string fragment;
};

// Resolves a URI reference relative to an entry, never to the host file system.
Target resolveReference(std::string_view base, std::string_view reference);

struct Metadata {
    std::string title;
    std::vector<std::string> authors;
    std::string language;
    std::string identifier;
    std::string version;
    std::string coverPath;
};

struct Item {
    std::string id;
    std::string path;
    std::string mediaType;
    std::string properties;
};

struct ContentsEntry {
    std::string label;
    Target target;
    std::size_t depth;
};

enum class RunKind { Text, LineBreak, Image, Anchor };

struct Run {
    RunKind kind;
    // Text, image archive path, or anchor id, depending on the kind.
    std::string value;
    bool bold = false;
    bool italic = false;
};

struct Block {
    unsigned headingLevel = 0;
    std::vector<Run> runs;
};

class Archive;

class Book {
public:
    explicit Book(const std::string& filename);
    ~Book();

    const Metadata& metadata() const { return metadata_; }
    const std::vector<Item>& manifest() const { return manifest_; }
    const std::vector<std::size_t>& spine() const { return spine_; }
    const std::vector<ContentsEntry>& contents() const { return contents_; }

    std::vector<Block> readChapter(std::size_t spineIndex) const;
    std::string readImage(std::string_view path) const;

private:
    std::unique_ptr<Archive> archive_;
    Metadata metadata_;
    std::vector<Item> manifest_;
    std::vector<std::size_t> spine_;
    std::vector<ContentsEntry> contents_;
};

} // namespace poket::epub
