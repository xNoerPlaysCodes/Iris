#pragma once

#include "nutils/types.hpp"
#include <filesystem>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>
#include <optional>

namespace iris {
    struct image {
        std::vector<u8> data;
        u32 width = {};
        u32 height = {};
        u32 channels = {};
    };

    struct texture {
        friend constexpr bool operator==(texture, u32) noexcept;
        friend constexpr bool operator==(u32, texture) noexcept;

        friend constexpr bool operator!=(texture, u32) noexcept;
        friend constexpr bool operator!=(u32, texture) noexcept;
    public:
        static constexpr u32 invalid = 0;
    private:
        u32 gl_id = invalid;
    public:
        [[nodiscard]] constexpr u32& operator()() noexcept {
            return this->gl_id;
        }

        [[nodiscard]] constexpr u32 view() const noexcept {
            return this->gl_id;
        }

        constexpr texture& operator=(u32 val) noexcept {
            this->gl_id = val;
            return *this;
        }

        [[nodiscard]] constexpr bool valid() const noexcept {
            return this->gl_id != 0;
        }

        constexpr texture() noexcept = default;
        constexpr texture(u32 val) noexcept : gl_id(val) {}
        constexpr ~texture() = default;
    };
    
    struct font {
    private:
        struct pimpl;
        std::shared_ptr<pimpl> impl;

        friend class renderer;
        friend class asset_manager;
    public:
        image bitmap = {};
        texture atlas = texture::invalid;
        f32 size = {};
        u32 codepoint_first = {};
        u32 n_codepoints = {};

        constexpr font() noexcept = default;
        constexpr font(const image &bitmap, texture atlas, f32 size, u32 codepoint_first, u32 n_codepoints) noexcept
            : bitmap(bitmap)
            , atlas(atlas)
            , size(size)
            , codepoint_first(codepoint_first)
            , n_codepoints(n_codepoints)
        {}
    };

    constexpr bool operator==(texture lhs, u32 rhs) noexcept {
        return lhs.gl_id == rhs;
    }

    constexpr bool operator==(u32 lhs, texture rhs) noexcept {
        return lhs == rhs.gl_id;
    }

    constexpr bool operator!=(texture lhs, u32 rhs) noexcept {
        return lhs.gl_id != rhs;
    }

    constexpr bool operator!=(u32 lhs, texture rhs) noexcept {
        return lhs != rhs.gl_id;
    }

    class asset_manager {
    public:
        struct config {
            bool auto_unload : 1;

            config() noexcept
                : auto_unload(false)
            {}
        };
    private:
        std::jthread cleanup_thread;

        std::mutex registered_images_mutex;
        std::unordered_map<std::string, image> registered_images;
        std::mutex registered_fonts_mutex;
        std::unordered_map<std::string, font> registered_fonts;
        config config;

        /// @brief Load image from given data
        void intl_load_image(const std::vector<u8> &data, const std::string &key) noexcept;
        
        /// @brief Load image from given data
        void intl_load_font(const std::vector<u8> &data, f32 font_size, const std::string &key) noexcept;
    public:
        /// @brief Load image from provided path, and register it with key
        void load_image(const std::filesystem::path &path, const std::string &key) noexcept;

        /// @brief Load image from provided data, and register it with key
        void load_image(const std::vector<u8> &data, const std::string &key) noexcept;
        
        /// @brief Load font from provided path, and register it with key
        void load_font(const std::filesystem::path &path, f32 font_size, const std::string &key) noexcept;

        /// @brief Load font from provided data, and register it with key
        void load_font(const std::vector<u8> &data, f32 font_size, const std::string &key) noexcept;

        /// @brief Return optional reference to image with provided key if exists
        [[nodiscard]] std::optional<std::reference_wrapper<image>> image(const std::string &key) noexcept;
        
        /// @brief Return optional reference to font with provided key if exists
        [[nodiscard]] std::optional<std::reference_wrapper<font>> font(const std::string &key) noexcept;

        asset_manager(struct config config = {}) noexcept;
        ~asset_manager();
    };
}
