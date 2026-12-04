#pragma once

#include "archive.hpp"
#include <pugixml.hpp>

namespace poket::epub {

inline constexpr std::size_t maxXmlBytes = 512 * 1024;

inline std::string_view localName(std::string_view name) {
    const auto colon = name.find(':');
    return colon == std::string_view::npos ? name : name.substr(colon + 1);
}

inline pugi::xml_node child(pugi::xml_node parent, std::string_view name) {
    for (auto node : parent.children()) {
        if (node.type() == pugi::node_element && localName(node.name()) == name) return node;
    }
    return {};
}

inline bool isSpace(char ch) {
    return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n';
}

inline bool hasToken(std::string_view list, std::string_view token) {
    while (!list.empty()) {
        while (!list.empty() && isSpace(list.front())) list.remove_prefix(1);
        const auto end = list.find_first_of(" \t\r\n");
        if (list.substr(0, end) == token) return true;
        if (end == std::string_view::npos) break;
        list.remove_prefix(end);
    }
    return false;
}

class Xml {
public:
    Xml(Archive& archive, std::string_view path) : bytes_(archive.read(path, maxXmlBytes)) {
        if (!document_.load_buffer_inplace(bytes_.data(), bytes_.size(),
                                          pugi::parse_default | pugi::parse_ws_pcdata,
                                          pugi::encoding_utf8)) {
            throw Error("Invalid XML: " + std::string(path));
        }

        // Validate structure without recursive calls before walking any content.
        unsigned depth = 1;
        unsigned count = 0;
        auto node = document_.first_child();
        while (node) {
            if (++count > 12000 || depth > 48) throw Error("EPUB XML is too complex");
            if (node.first_child()) {
                node = node.first_child();
                ++depth;
                continue;
            }
            while (node && !node.next_sibling()) {
                node = node.parent();
                --depth;
                if (node == document_) break;
            }
            node = node.next_sibling();
        }
    }

    pugi::xml_node root() const { return document_.document_element(); }

private:
    std::string bytes_;
    pugi::xml_document document_;
};

} // namespace poket::epub
