#include <poket/preferences.hpp>

#include <array>

namespace poket {

reader::Layout readingLayout(const Preferences& preferences) {
    constexpr std::array widths{364.0f, 344.0f, 316.0f};
    constexpr std::array heights{176.0f, 172.0f, 160.0f};
    constexpr std::array scales{0.52f, 0.62f, 0.77f};
    constexpr std::array lineHeights{16.0f, 19.0f, 24.0f};
    constexpr std::array lineOffsets{-2.0f, 0.0f, 5.0f};
    constexpr std::array gaps{3.0f, 5.0f, 8.0f};
    const auto margins = static_cast<unsigned>(preferences.margins);
    const auto size = static_cast<unsigned>(preferences.size);
    const auto spacing = static_cast<unsigned>(preferences.spacing);
    return {widths.at(margins), heights.at(margins), scales.at(size),
            lineHeights.at(size) + lineOffsets.at(spacing), gaps.at(spacing)};
}

} // namespace poket
