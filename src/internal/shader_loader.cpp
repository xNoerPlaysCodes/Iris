#include "shader_loader.hpp"
#include "error.hpp"
#include "iris/runtime.hpp"

#include <exception>
#include <resources/fb_blit_frag.glsl.h>

namespace iris::internal {
    [[nodiscard]] u32 get_shader_program(shader_type type) noexcept {
        iris::error(error_code::unimplemented, "get_shader_program is unimplemented");
        std::terminate();
    }
}
