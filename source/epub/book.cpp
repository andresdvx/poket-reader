#include "xml.hpp"

#include <algorithm>
#include <map>

namespace poket::epub {
namespace {

void appendLabel(pugi::xml_node node, std::string& label) {
    if (node.type() == pugi::node_pcdata || node.type() == pugi::node_cdata) {
        label += node.value();
    } else {
        for (auto nested : node.children()) appendLabel(nested, label);
    }
}

std::string labelFor(pugi::xml_node node) {
    std::string raw;
    appendLabel(node, raw);
    std::string result;
    bool space = false;
    for (char ch : raw) {
        if (isSpace(ch)) {
            space = !result.empty();
        } else {
            if (space) result += ' ';
            result += ch;
            space = false;
        }
    }
    return result;
}

void addContents(std::vector<ContentsEntry>& entries, std::string_view base,
                 pugi::xml_node label, const char* href, std::size_t depth) {
    if (!*href) return;
    std::string text = labelFor(label);
    if (!text.empty()) {
        if (entries.size() >= 4096) throw Error("EPUB table of contents is too large");
        entries.push_back({std::move(text), resolveReference(base, href), depth});
    }
}

void readNcx(pugi::xml_node list, std::string_view base, std::size_t depth,
             std::vector<ContentsEntry>& entries) {
    for (auto point : list.children()) {
        if (localName(point.name()) != "navPoint") continue;
        addContents(entries, base, child(child(point, "navLabel"), "text"),
                    child(point, "content").attribute("src").value(), depth);
        readNcx(point, base, depth + 1, entries);
    }
}

void readNavList(pugi::xml_node list, std::string_view base, std::size_t depth,
                 std::vector<ContentsEntry>& entries) {
    for (auto item : list.children()) {
        if (localName(item.name()) != "li") continue;
        const auto link = child(item, "a");
        addContents(entries, base, link, link.attribute("href").value(), depth);
        readNavList(child(item, "ol"), base, depth + 1, entries);
    }
}

bool isToc(pugi::xml_node node) {
    for (auto attribute : node.attributes()) {
        const std::string_view name(attribute.name());
        if (name == "epub:type" && hasToken(attribute.value(), "toc")) return true;
        const auto colon = name.find(':');
        if (colon == std::string_view::npos || name.substr(colon + 1) != "type"
            || !hasToken(attribute.value(), "toc")) continue;
        const std::string declaration = "xmlns:" + std::string(name.substr(0, colon));
        for (auto scope = node; scope; scope = scope.parent()) {
            if (auto value = scope.attribute(declaration.c_str())) {
                if (std::string_view(value.value()) == "http://www.idpf.org/2007/ops") return true;
                break;
            }
        }
    }
    return false;
}

pugi::xml_node findToc(pugi::xml_node root) {
    if (localName(root.name()) == "nav" && isToc(root)) return root;
    for (auto nested : root.children()) {
        if (auto result = findToc(nested)) return result;
    }
    return {};
}

bool isXhtml(const Item& item) {
    return item.mediaType == "application/xhtml+xml";
}

} // namespace

Book::Book(const std::string& filename) : archive_(std::make_unique<Archive>(filename)) {
    if (archive_->read("mimetype", 32) != "application/epub+zip") {
        throw Error("Invalid EPUB mimetype");
    }
    if (archive_->contains("META-INF/encryption.xml")) {
        throw Error("Encrypted or obfuscated EPUB resources are unsupported");
    }

    std::string packagePath;
    {
        const Xml container(*archive_, "META-INF/container.xml");
        if (localName(container.root().name()) != "container") throw Error("Invalid EPUB container");
        for (auto rootfile : child(container.root(), "rootfiles").children()) {
            if (localName(rootfile.name()) != "rootfile") continue;
            if (std::string_view(rootfile.attribute("media-type").value()) !=
                "application/oebps-package+xml") continue;
            const auto target = resolveReference({}, rootfile.attribute("full-path").value());
            if (!target.fragment.empty()) throw Error("Invalid EPUB package reference");
            packagePath = target.path;
            break;
        }
    }
    if (packagePath.empty()) throw Error("EPUB package not found");

    std::string navPath;
    std::string ncxPath;
    {
        const Xml package(*archive_, packagePath);
        const auto root = package.root();
        metadata_.version = root.attribute("version").value();
        if (localName(root.name()) != "package" ||
            (metadata_.version != "2.0" && metadata_.version != "3.0")) {
            throw Error("Unsupported EPUB package version");
        }
        const std::string_view identifierId(root.attribute("unique-identifier").value());
        std::string coverId;
        for (auto node : child(root, "metadata").children()) {
            const auto name = localName(node.name());
            if (name == "title" && metadata_.title.empty()) {
                metadata_.title = labelFor(node);
            } else if (name == "creator") {
                auto author = labelFor(node);
                if (!author.empty()) metadata_.authors.push_back(std::move(author));
            } else if (name == "language" && metadata_.language.empty()) {
                metadata_.language = labelFor(node);
            } else if (name == "identifier" && (metadata_.identifier.empty() ||
                       (!identifierId.empty() && identifierId == node.attribute("id").value()))) {
                metadata_.identifier = labelFor(node);
            } else if (name == "meta") {
                if (std::string_view(node.attribute("name").value()) == "cover") {
                    coverId = node.attribute("content").value();
                }
                if (std::string_view(node.attribute("property").value()) == "rendition:layout"
                    && labelFor(node) == "pre-paginated") {
                    throw Error("Fixed-layout EPUB is unsupported");
                }
            }
        }
        if (metadata_.title.empty()) throw Error("EPUB title is missing");

        std::map<std::string, std::size_t, std::less<>> byId;
        for (auto node : child(root, "manifest").children()) {
            if (localName(node.name()) != "item") continue;
            const auto target = resolveReference(packagePath, node.attribute("href").value());
            Item item{node.attribute("id").value(), target.path,
                      node.attribute("media-type").value(), node.attribute("properties").value()};
            if (item.id.empty() || item.mediaType.empty() || !*node.attribute("href").value()
                || !target.fragment.empty() || !byId.emplace(item.id, manifest_.size()).second) {
                throw Error("Invalid EPUB manifest item");
            }
            if (hasToken(item.properties, "nav") && isXhtml(item) && navPath.empty()) {
                navPath = item.path;
            }
            if (item.mediaType.compare(0, 6, "image/") == 0) {
                if (hasToken(item.properties, "cover-image")) metadata_.coverPath = item.path;
                if (item.id == coverId && metadata_.coverPath.empty()) metadata_.coverPath = item.path;
            }
            manifest_.push_back(std::move(item));
        }

        const auto spine = child(root, "spine");
        const auto toc = byId.find(spine.attribute("toc").value());
        if (toc != byId.end()) ncxPath = manifest_[toc->second].path;
        for (auto node : spine.children()) {
            if (localName(node.name()) != "itemref") continue;
            const auto entry = byId.find(node.attribute("idref").value());
            if (entry == byId.end()) throw Error("Unknown EPUB spine item");
            if (hasToken(node.attribute("properties").value(), "rendition:layout-pre-paginated")) {
                throw Error("Fixed-layout EPUB spine item is unsupported");
            }
            if (std::string_view(node.attribute("linear").value()) == "no") continue;
            const auto& item = manifest_[entry->second];
            if (!isXhtml(item) || !archive_->contains(item.path)) {
                throw Error("Missing or unsupported EPUB spine entry: " + item.path);
            }
            spine_.push_back(entry->second);
        }
    }
    if (spine_.empty()) throw Error("EPUB spine has no readable chapters");

    if (!navPath.empty()) {
        const Xml navigation(*archive_, navPath);
        readNavList(child(findToc(navigation.root()), "ol"), navPath, 0, contents_);
    }
    if (contents_.empty() && !ncxPath.empty()) {
        const Xml navigation(*archive_, ncxPath);
        readNcx(child(navigation.root(), "navMap"), ncxPath, 0, contents_);
    }
}

Book::~Book() = default;

std::string Book::readImage(std::string_view path) const {
    const auto item = std::find_if(manifest_.begin(), manifest_.end(), [path](const Item& candidate) {
        return candidate.path == path && (candidate.mediaType == "image/jpeg"
                                         || candidate.mediaType == "image/png");
    });
    if (item == manifest_.end()) throw Error("Image must be a declared PNG or JPEG resource");
    return archive_->read(path, 2 * 1024 * 1024);
}

} // namespace poket::epub
