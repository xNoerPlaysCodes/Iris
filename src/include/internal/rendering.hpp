#pragma once

#include "gl_render_layer.hpp"
#include "iris/core/asset_manager.hpp"
#include <iris/graphics/rendering.hpp>

namespace iris {
    struct gl_resources {
        gl::object obj_quad;
        gl::object obj_fb_blit;
        gl::object obj_text;
    };

    struct renderer::pimpl {
        gl_resources resources = {};
        font default_font;

        constexpr pimpl(font &&default_font) noexcept
            : default_font(std::move(default_font))
        {}
    };
}
