#pragma once

#include <iris/core/asset_manager.hpp>
#include <lib/stb_truetype.h>

namespace iris {
    struct font::pimpl {
        std::array<stbtt_aligned_quad, 95> aligned_quads;
        std::array<stbtt_packedchar, 95> packed_chars;
        f32 pixel_scale;
        f32 ascent_em;
    };
}
