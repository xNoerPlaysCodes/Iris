#pragma once

#include "assert.hpp"
#include "cli_parser.hpp"
#include "iris/scripting.hpp"
#include "internal/scripting.hpp"
#include "utilities.hpp"
#include <iris/runtime.hpp>
#include <spdlog/spdlog.h>
#include <gl_render_layer.hpp>

#define Iris_EncodeGLVersion(major, minor) ((major * 10) + (minor))
#define Iris_DecodeGLVersionMajor(encoded) ((encoded) / 10)
#define Iris_DecodeGLVersionMinor(encoded) ((encoded) % 10)

namespace iris::internal {
    struct global_state {
        char emergency_buffer[4096] = {};
        struct {
            gl::framebuffer default_fb = {};
            gl::framebuffer bound_fb = {};
            u32 bound_texture = 0;
            u32 bound_program = 0;

            u32 texture_unit_freelist = 0;
            u32 max_texture_units = 0;
            u32 gl_version = 0;
        } gl_state;
        util::timer_t init_timer { false };
        std::optional<std::vector<cli_argument>> args;
        std::optional<script::context> scripting_context = std::nullopt;
        log_hook log_hook = nullptr;
        error_hook error_hook = nullptr;
        u32 crash_handlers = 0;
        bool initialized = false;
    };

    extern global_state g_state;
    
    using scoped_crash = util::scoped_action<
        []() -> void {
            ++g_state.crash_handlers;
        },
        []() -> void {
            IrisAssert(g_state.crash_handlers != 0);
            --g_state.crash_handlers;
        }
    >;
}
