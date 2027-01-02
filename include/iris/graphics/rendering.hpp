#pragma once

#include <chrono>
#include <glm/glm.hpp>
#include "glm/fwd.hpp"
#include "iris/core/asset_manager.hpp"
#include "iris/types.hpp"
#include "iris/graphics/windowing.hpp"

namespace iris {
    namespace gl {
        struct framebuffer;
    }

    class renderer {
    public:
        struct config {
            glm::vec2 viewport_size_override;
            glm::vec2 viewport_offset_override;
            u32 fps;
            bool gles : 1;
            bool scaled_rendering : 1;

            config() noexcept
                : viewport_size_override(-1, -1)
                , viewport_offset_override(-1, -1)
                , fps(60)
                , gles(false)
                , scaled_rendering(true)
            {};

            ~config() noexcept {}
        };

        /// @brief Filter Mode for Nearest Neighbour
        static constexpr u32 filter_nearest_neighbour = 0x1;

        /// @brief Filter Mode for Linear Interpolation
        static constexpr u32 filter_linear = 0x2;
    private:
        struct drawcall;
        struct pimpl;
        constexpr static f32 max_z_order = 1024.f;

        std::vector<drawcall> drawcalls;
        const window &window;
        config config;
        glm::vec2 viewport_size_;
        glm::vec2 viewport_offset_ = { 0, 0 };
        std::chrono::time_point<std::chrono::steady_clock> frame_start;
        f64 slept_frame_time = 0.f;
        pimpl *impl = nullptr;
        f32 z_order = max_z_order;
        bool begin_frame_called = false;

        void pre_draw_check() const noexcept;
        void flush_drawcalls() noexcept;
        [[nodiscard]] gl::framebuffer create_framebuffer(glm::vec2 size) const noexcept;
    public:
        /// @brief Clear the screen
        void clear(rgba_color color = { 14, 14, 14, 255 }) noexcept;

        /// @brief Begin Frame
        /// @note Call this before doing anything graphical with the renderer
        void begin_frame() noexcept;

        /// @brief End Frame
        /// @note Call this to avoid crashing lol
        /// @note Also call this AFTER begin_frame... yeah.
        /// @return Return frame time
        f64 end_frame() noexcept;

        /// @brief Query viewport size
        [[nodiscard]] glm::vec2 viewport_size() const noexcept;

        /// @brief Query viewport offset
        [[nodiscard]] glm::vec2 viewport_offset() const noexcept;

        /// @brief Draw a rectangle
        void draw_rectangle(glm::vec2 pos, glm::vec2 size, rgba_color color) noexcept;

        /// @brief Draw a textured rectangle
        void draw_rectangle(glm::vec2 pos, glm::vec2 size, const texture &tx) noexcept;

        /// @brief Draw text
        void draw_text(glm::vec2 pos, const std::string &text, const font &font, float font_size) noexcept;

        /// @brief Draw the FPS counter
        void draw_fps(glm::vec2 pos = { 10, 10 }) noexcept;

        /// @brief Load a texture
        /// @note Check validity with texture::valid()
        [[nodiscard]] texture load_texture(const image &image, u32 filter = filter_linear) const noexcept;

        /// @brief Unload a texture
        void unload_texture(texture &texture) const noexcept;

        /// @brief Create a renderer pertaining to a specific window and a default config
        renderer(const class window &window, struct config cfg = {}) noexcept;

        ~renderer();
    };
}
