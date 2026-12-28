#include "Picture.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

// бібліотека stb складається із самих .hpp: ці рядки кажуть покласти її код саме в цей файл
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_RESIZE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#include <stb_image.h>
#include <stb_image_resize2.h>

namespace gc::mod {
    game::Maps::Pixels loadPicture(const std::filesystem::path& file) {
        constexpr int SIZE = game::Maps::SIZE;
        std::ifstream input{file, std::ios::binary};
        if (!input) {
            throw std::runtime_error("файл не відкривається");
        }
        const std::vector<char> data{std::istreambuf_iterator<char>{input}, {}};

        int width = 0;
        int height = 0;
        int channels = 0;
        const std::unique_ptr<stbi_uc, void (*)(void*)> image{
                stbi_load_from_memory(reinterpret_cast<const stbi_uc*>(data.data()), static_cast<int>(data.size()),
                                      &width, &height, &channels, 4),  // 4: завжди RGBA
                stbi_image_free};
        if (!image) {
            throw std::runtime_error(std::string{"це не PNG і не JPEG: "} + stbi_failure_reason());
        }

        // довша сторона займе всю мапу, коротша стане посередині
        const int longest = std::max(width, height);
        const int newWidth = std::max(width * SIZE / longest, 1);
        const int newHeight = std::max(height * SIZE / longest, 1);
        const int left = (SIZE - newWidth) / 2;
        const int top = (SIZE - newHeight) / 2;

        game::Maps::Pixels pixels(game::Maps::BYTES);  // нулі: прозоро
        auto* corner = pixels.data() + static_cast<std::ptrdiff_t>((top * SIZE + left) * 4);
        if (!stbir_resize_uint8_srgb(image.get(), width, height, 0, corner, newWidth, newHeight, SIZE * 4,
                                     STBIR_RGBA)) {
            throw std::runtime_error("не вдалося змінити розмір");
        }
        return pixels;
    }
}  // namespace gc::mod
