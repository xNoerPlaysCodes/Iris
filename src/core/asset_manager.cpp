#include <chrono>
#include <fstream>
#include <iris/core/asset_manager.hpp>
#include <internal/asset_manager.hpp>
#include <optional>
#include <stop_token>
#include <thread>
#include "assert.hpp"
#include "error.hpp"
#include "glm/ext/vector_uint2_sized.hpp"
#include "lib/stb_image.h"
#include "lib/stb_truetype.h"

namespace iris {
    asset_manager::asset_manager(struct config config) noexcept {
        if (config.auto_unload) {
            this->cleanup_thread = std::jthread([&](std::stop_token st) -> void {
                while (!st.stop_requested()) {
                    std::this_thread::sleep_for(std::chrono::milliseconds(50));
                }
            });
        }
        this->config = config;
    }

    void asset_manager::intl_load_image(const std::vector<u8> &data, const std::string &key) noexcept {
        {
            std::lock_guard<std::mutex> _(this->registered_images_mutex);
            if (this->registered_images.find(key) != this->registered_images.end()) {
                iris::error(error_code::duplicate, fmt::format("{} is already a registered image", key));
                return;
            }
        }

        i32 width, height;
        i32 channels;
        // Is this ever going to fail?
        IrisAssert(data.size() <= std::numeric_limits<u32>::max());
        u8 *pixel_data = stbi_load_from_memory(data.data(), static_cast<u32>(data.size()), &width, &height, &channels, 0);

        IrisAssert(pixel_data != nullptr);

        if (channels < 4) {
            u8 *new_pixel_data = new u8[width * height * 4];
            for (size_t i = 0; i < static_cast<size_t>(width * height); ++i) {
                new_pixel_data[i*4+0] = pixel_data[i*3+0];
                new_pixel_data[i*4+1] = pixel_data[i*3+1];
                new_pixel_data[i*4+2] = pixel_data[i*3+2];
                new_pixel_data[i*4+3] = 255;
            }

            stbi_image_free(pixel_data);
            pixel_data = new_pixel_data;
            channels = 4;
        }

        struct image image = {
            .data = {},
            .width = u32(width),
            .height = u32(height),
            .channels = u32(channels),
        };
        size_t sz = width * height * channels;
        image.data.reserve(sz);
        image.data.insert(image.data.begin(), pixel_data, pixel_data + sz);

        {
            std::lock_guard<std::mutex> _(registered_images_mutex);
            registered_images[key] = std::move(image);
        }
    }

    void asset_manager::intl_load_font(const std::vector<u8> &data, f32 font_size, const std::string &key) noexcept {
        {
            std::lock_guard<std::mutex> _(this->registered_fonts_mutex);
            if (this->registered_fonts.find(key) != this->registered_fonts.end()) {
                iris::error(error_code::duplicate, fmt::format("{} is already a registered font", key));
                return;
            }
        }
        i32 font_count = stbtt_GetNumberOfFonts(data.data());
        if (font_count == -1) {
            iris::error(error_code::malformed_input, "Input data is not a valid font");
        }

        glm::u32vec2 atlas_size = { 1024, 1024 };
        std::vector<u8> atlas_bitmap;
        atlas_bitmap.resize(atlas_size.x * atlas_size.y * 1);

        constexpr u32 codepoint_first = ' ';
        constexpr u32 codepoint_last = '~';
        constexpr u32 n_codepoints = 95;

        std::array<stbtt_packedchar, n_codepoints> packed_chars;
        std::array<stbtt_aligned_quad, n_codepoints> aligned_quads;

        stbtt_pack_context ctx;

        stbtt_PackBegin(
            &ctx,
            atlas_bitmap.data(),
            static_cast<u32>(atlas_size.x),
            static_cast<u32>(atlas_size.y),
            0,
            1,
            nullptr
        );

        stbtt_PackFontRange(
            &ctx,
            data.data(),
            0,
            font_size,
            codepoint_first,
            n_codepoints,
            packed_chars.data()
        );

        stbtt_PackEnd(&ctx);

        for (u32 i = 0; i < n_codepoints; ++i) {
            f32 _;

            stbtt_GetPackedQuad(
                packed_chars.data(),
                atlas_size.x,
                atlas_size.y,
                i,
                &_,
                &_,
                aligned_quads.data() + i,
                0
            );
        }

        struct image image = {
            .data = std::move(atlas_bitmap),
            .width = atlas_size.x,
            .height = atlas_size.y,
            .channels = 1,
        };

        struct font font {
            std::move(image),
            texture::invalid,
            font_size,
            codepoint_first,
            n_codepoints,
        };

        stbtt_fontinfo info;
        if (!stbtt_InitFont(&info, data.data(), stbtt_GetFontOffsetForIndex(data.data(), 0))) {
            iris::error(error_code::malformed_input, "Invalid font file");
            return;
        }

        f32 pixel_scale = stbtt_ScaleForMappingEmToPixels(&info, 1.0f)
                        / stbtt_ScaleForPixelHeight(&info, font.size);
            
        i32 _;
        i32 ascent;
        stbtt_GetFontVMetrics(&info, &ascent, &_, &_);

        font.impl.reset(new font::pimpl {
            .aligned_quads = std::move(aligned_quads),
            .packed_chars = std::move(packed_chars),
            .pixel_scale = pixel_scale,
            .ascent_em = ascent * stbtt_ScaleForMappingEmToPixels(&info, 1.0f)
        });

        {
            std::lock_guard<std::mutex> _(registered_fonts_mutex);
            registered_fonts.emplace(key, std::move(font));
        }
    }

    void asset_manager::load_image(const std::vector<u8> &data, const std::string &key) noexcept {
        if (data.size() == 0) {
            iris::error(error_code::malformed_input, "Input data vector size() was 0 bytes");
            return;
        }

        this->intl_load_image(data, key);
    }

    static std::optional<std::vector<u8>> file_load_data(const std::filesystem::path &path) noexcept {
        if (!std::filesystem::exists(path)) {
            iris::error(error_code::file_not_found, path.string());
            return std::nullopt;
        }

        std::ifstream file(path, std::ios::binary);

        if (!file.is_open()) {
            iris::error(error_code::filesystem_error);
            return std::nullopt;
        }

        file.seekg(0, std::ios::end);
        std::vector<u8> data;
        data.resize(file.tellg());
        file.seekg(0, std::ios::beg);

        file.read((char*) data.data(), data.size());
        file.close();

        return data;
    }

    void asset_manager::load_image(const std::filesystem::path &path, const std::string &key) noexcept {
        auto data = file_load_data(path);
        if (!data) {
            return;
        }
        this->intl_load_image(*data, key);
    }

    void asset_manager::load_font(const std::vector<u8> &data, f32 font_size, const std::string &key) noexcept {
        intl_load_font(data, font_size, key);
    }
    
    void asset_manager::load_font(const std::filesystem::path &path, f32 font_size, const std::string &key) noexcept {
        auto data = file_load_data(path);
        if (!data) {
            return;
        }
        this->intl_load_font(*data, font_size, key);
    }

    template<typename T>
    std::optional<std::reference_wrapper<T>> get(const std::string &key, auto &mutex, auto &map) noexcept {
        std::lock_guard<std::mutex> _(mutex);
        if (map.find(key) == map.end()) {
            iris::error(error_code::malformed_input, fmt::format("{} was not registered", key));
            return std::nullopt;
        }

        return map.at(key);
    }

    std::optional<std::reference_wrapper<image>> asset_manager::image(const std::string &key) noexcept {
        return get<struct image>(key, registered_images_mutex, registered_images);
    }
    
    std::optional<std::reference_wrapper<font>> asset_manager::font(const std::string &key) noexcept {
        return get<struct font>(key, registered_fonts_mutex, registered_fonts);
    }

    asset_manager::~asset_manager() {
        this->cleanup_thread.request_stop();
        if (this->cleanup_thread.joinable()) {
            this->cleanup_thread.join();
        }
    }
}
