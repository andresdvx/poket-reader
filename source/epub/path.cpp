#include <poket/epub.hpp>

namespace poket::epub {
namespace {

int hexDigit(char value) {
    if (value >= '0' && value <= '9') return value - '0';
    if (value >= 'a' && value <= 'f') return value - 'a' + 10;
    if (value >= 'A' && value <= 'F') return value - 'A' + 10;
    return -1;
}

std::string decode(std::string_view input, bool path) {
    std::string result;
    for (std::size_t i = 0; i < input.size(); ++i) {
        char ch = input[i];
        if (ch == '%') {
            if (i + 2 >= input.size()) throw Error("Incomplete EPUB URI escape");
            const int high = hexDigit(input[i + 1]);
            const int low = hexDigit(input[i + 2]);
            if (high < 0 || low < 0) throw Error("Invalid EPUB URI escape");
            ch = static_cast<char>((high << 4) | low);
            i += 2;
            if (path && ch == '/') throw Error("Encoded EPUB path separator");
        }
        if (static_cast<unsigned char>(ch) < 32 || (path && (ch == '\\' || ch == ':'))) {
            throw Error("Invalid EPUB URI character");
        }
        result += ch;
    }
    return result;
}

} // namespace

Target resolveReference(std::string_view base, std::string_view reference) {
    if (reference.size() > 1024) throw Error("EPUB reference is too long");
    const auto hash = reference.find('#');
    const auto relative = reference.substr(0, hash);
    if (relative.find('?') != std::string_view::npos
        || (!relative.empty() && relative.front() == '/')) {
        throw Error("EPUB reference is not a relative archive path");
    }

    Target result;
    if (hash != std::string_view::npos) result.fragment = decode(reference.substr(hash + 1), false);
    if (relative.empty() && !base.empty()) {
        result.path = base;
        return result;
    }

    const auto parent = base.rfind('/');
    if (parent != std::string_view::npos) result.path = base.substr(0, parent);
    const std::string decoded = decode(relative, true);
    std::string_view remaining(decoded);
    while (!remaining.empty()) {
        const auto slash = remaining.find('/');
        const auto part = remaining.substr(0, slash);
        if (part == "..") {
            if (result.path.empty()) throw Error("EPUB path escapes the archive root");
            const auto last = result.path.rfind('/');
            result.path.resize(last == std::string::npos ? 0 : last);
        } else if (!part.empty() && part != ".") {
            if (!result.path.empty()) result.path += '/';
            result.path += part;
        }
        if (slash == std::string_view::npos) break;
        remaining.remove_prefix(slash + 1);
    }
    if (result.path.empty() || result.path.size() > 511) throw Error("Invalid EPUB entry path");
    return result;
}

} // namespace poket::epub
