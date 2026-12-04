#pragma once

#include <cstdint>
#include <optional>
#include <string_view>
#include <vector>

namespace poket {

struct Cover {
    unsigned width;
    unsigned height;
    std::vector<std::uint16_t> pixels;
};

std::optional<Cover> decodeCover(std::string_view bytes);
std::optional<Cover> decodeIllustration(std::string_view bytes, unsigned maxHeight);

} // namespace poket
