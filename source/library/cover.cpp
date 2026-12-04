#include <poket/cover.hpp>

#include <algorithm>
#include <cstdlib>
#include <memory>

namespace {

constexpr std::size_t imageAllocationLimit = 16 * 1024 * 1024;

void* allocateImage(std::size_t size) {
    return size <= imageAllocationLimit ? std::malloc(size) : nullptr;
}

void* resizeImage(void* pointer, std::size_t size) {
    return size <= imageAllocationLimit ? std::realloc(pointer, size) : nullptr;
}

} // namespace

#define STBI_MALLOC(size) allocateImage(size)
#define STBI_REALLOC(pointer, size) resizeImage(pointer, size)
#define STBI_FREE(pointer) std::free(pointer)
#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#define STBI_NO_HDR
#define STBI_NO_LINEAR
#define STBI_NO_STDIO
#define STBI_NO_SIMD
#define STBI_MAX_DIMENSIONS 4096
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

namespace poket {
namespace {

std::optional<Cover> decode(std::string_view bytes, unsigned maxWidth, unsigned maxHeight) {
    if (bytes.empty() || bytes.size() > 2 * 1024 * 1024) return std::nullopt;
    const auto* buffer = reinterpret_cast<const stbi_uc*>(bytes.data());
    const auto length = static_cast<int>(bytes.size());
    int width = 0;
    int height = 0;
    int channels = 0;
    if (!stbi_info_from_memory(buffer, length, &width, &height, &channels)
        || width < 1 || height < 1 || width > 4096 || height > 4096
        || width * height > 3 * 1024 * 1024) return std::nullopt;

    std::unique_ptr<stbi_uc, decltype(&stbi_image_free)> image(
        stbi_load_from_memory(buffer, length, &width, &height, &channels, STBI_rgb_alpha),
        stbi_image_free);
    if (!image) return std::nullopt;
    const auto scale = std::min({1.0f, static_cast<float>(maxWidth) / width,
                                static_cast<float>(maxHeight) / height});
    Cover cover{std::max(1u, static_cast<unsigned>(width * scale)),
                std::max(1u, static_cast<unsigned>(height * scale)), {}};
    cover.pixels.reserve(cover.width * cover.height);
    for (unsigned y = 0; y < cover.height; ++y) {
        for (unsigned x = 0; x < cover.width; ++x) {
            const auto index = 4 * ((y * height / cover.height) * width + x * width / cover.width);
            const auto* pixel = image.get() + index;
            const unsigned alpha = pixel[3];
            const auto blend = [alpha](unsigned sample, unsigned paper) {
                return (sample * alpha + paper * (255 - alpha)) / 255;
            };
            cover.pixels.push_back(static_cast<std::uint16_t>(
                ((blend(pixel[0], 247) >> 3) << 11) |
                ((blend(pixel[1], 241) >> 2) << 5) |
                (blend(pixel[2], 226) >> 3)));
        }
    }
    return cover;
}

} // namespace

std::optional<Cover> decodeCover(std::string_view bytes) {
    return decode(bytes, 96, 128);
}

std::optional<Cover> decodeIllustration(std::string_view bytes, unsigned maxHeight) {
    return decode(bytes, 128, std::clamp(maxHeight, 1u, 128u));
}

} // namespace poket
