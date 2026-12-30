#include "gl_render_layer.hpp"
#include "error.hpp"
#include "spdlog/spdlog.h"
#include "state.hpp"

#include <cstddef>
#include <gl.h>

#include <glm/gtc/type_ptr.hpp>
#include <string>
#include <string_view>
#include <iris/platform_macros.hpp>

using namespace iris::internal;

#ifdef Iris_Platform_Desktop
namespace callback {
    static void gl_debug(GLenum source, GLenum type, GLuint id, GLenum severity, GLsizei, const GLchar* message, const void*) {
        std::string srcStr;
        switch (source) {
            case GL_DEBUG_SOURCE_API:             srcStr = "API"; break;
            case GL_DEBUG_SOURCE_WINDOW_SYSTEM:   srcStr = "Window System"; break;
            case GL_DEBUG_SOURCE_SHADER_COMPILER: srcStr = "Shader Compiler"; break;
            case GL_DEBUG_SOURCE_THIRD_PARTY:     srcStr = "Third Party"; break;
            case GL_DEBUG_SOURCE_APPLICATION:     srcStr = "Application"; break;
            case GL_DEBUG_SOURCE_OTHER:           srcStr = "Other"; break;
        }

        std::string typeStr;
        switch (type) {
            case GL_DEBUG_TYPE_ERROR:               typeStr = "Error"; break;
            case GL_DEBUG_TYPE_DEPRECATED_BEHAVIOR: typeStr = "Deprecated Behavior"; break;
            case GL_DEBUG_TYPE_UNDEFINED_BEHAVIOR:  typeStr = "Undefined Behavior"; break;
            case GL_DEBUG_TYPE_PORTABILITY:         typeStr = "Portability"; break;
            case GL_DEBUG_TYPE_PERFORMANCE:         typeStr = "Performance"; break;
            case GL_DEBUG_TYPE_MARKER:              typeStr = "Marker"; break;
            case GL_DEBUG_TYPE_PUSH_GROUP:          typeStr = "Push Group"; break;
            case GL_DEBUG_TYPE_POP_GROUP:           typeStr = "Pop Group"; break;
            case GL_DEBUG_TYPE_OTHER:               typeStr = "Other"; break;
        }

        std::string sevStr;
        switch (severity) {
            case GL_DEBUG_SEVERITY_HIGH:         sevStr = "High"; break;
            case GL_DEBUG_SEVERITY_MEDIUM:       sevStr = "Medium"; break;
            case GL_DEBUG_SEVERITY_LOW:          sevStr = "Low"; break;
            case GL_DEBUG_SEVERITY_NOTIFICATION: sevStr = "Notification"; break;
        }

        std::vector<std::string> log_messages = {
            "Error Caught at:",
            "   Type: " + typeStr,
            "   Severity: " + sevStr,
            "   ID: " + std::to_string(id),
            "   Message: " + std::string(message),
            "   Source: " + srcStr,
        };

        for (const auto &l : log_messages) {
            spdlog::error("{}", l);
        }
    }
}
#endif

namespace iris::gl {
    std::string replace_all(std::string str, const std::string &from, const std::string &to) {
        if (from.empty())
            return str;

        std::size_t pos = 0;
        while ((pos = str.find(from, pos)) != std::string::npos) {
            str.replace(pos, from.length(), to);
            pos += to.length();
        }

        return str;
    }

    u32 compile_shader(std::string shader_version_string, std::string_view v, std::string_view f) noexcept {
        std::string vertex = v.data();
        vertex = replace_all(vertex, "//iris_replace_glsl_version", shader_version_string);
        std::string fragment = f.data();
        fragment = replace_all(fragment, "//iris_replace_glsl_version", shader_version_string);

        const char *vcs = vertex.c_str();
        const char *fcs = fragment.c_str();
        
        u32 vert, frag;
        char log[512] = {};

        vert = glCreateShader(GL_VERTEX_SHADER);
        frag = glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(vert, 1, &vcs, nullptr);
        glShaderSource(frag, 1, &fcs, nullptr);

        glCompileShader(vert);
        glGetShaderInfoLog(vert, 512, nullptr, log);
        bool unsucessful = false;
        if (log[0] != 0) {
            spdlog::error("Vertex Shader Compilation: {}", log);
            unsucessful = true;
        }
        glCompileShader(frag);
        memset(log, 0, 512);
        glGetShaderInfoLog(frag, 512, nullptr, log);
        if (log[0] != 0) {
            spdlog::error("Fragment Shader Compilation: {}", log);
            unsucessful = true;
        }

#ifdef Iris_Debug
        if (unsucessful) {
            iris::error(error_code::gl_error, "Shader compilation failed");
            std::exit(1);
        }
#endif

        u32 prog = glCreateProgram();
        glAttachShader(prog, vert);
        glAttachShader(prog, frag);

        glLinkProgram(prog);

        glDeleteShader(vert);
        glDeleteShader(frag);

        return prog;
    }


    void init(const init_config &cfg) noexcept {
        // Load OpenGL functions
        // NOTE: Platform implemented
        gl::init();
        glViewport(
            static_cast<i32>(cfg.viewport_offset.x),
            static_cast<i32>(cfg.viewport_offset.y),
            static_cast<i32>(cfg.viewport_size.x),
            static_cast<i32>(cfg.viewport_size.y)
        );

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        u32 units = g_state.gl_state.max_texture_units;
        i32 proxy_i32;
        glGetIntegerv(GL_MAX_TEXTURE_IMAGE_UNITS, &proxy_i32);
        units = proxy_i32;
        g_state.gl_state.max_texture_units = std::min(units, 32u);

        g_state.gl_state.texture_unit_freelist = std::numeric_limits<u32>::max();

        glEnable(GL_DEPTH_TEST);
        glDepthFunc(std::to_underlying(cfg.depth_func));

        spdlog::info("OpenGL initialized on \"{}\"", reinterpret_cast<const char*>(glGetString(GL_RENDERER)));
        spdlog::debug("GL_MAX_TEXTURE_IMAGE_UNITS: {} (hardware {})", g_state.gl_state.max_texture_units, units);

        if constexpr (platform::desktop) {
            i32 flags;
            glGetIntegerv(GL_CONTEXT_FLAGS, &flags);

            if (flags & GL_CONTEXT_FLAG_DEBUG_BIT) {
                glEnable(GL_DEBUG_OUTPUT);
                glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
                glDebugMessageControl(
                    GL_DONT_CARE,  // source
                    GL_DONT_CARE,  // type
                    GL_DEBUG_SEVERITY_LOW,  // severity to filter
                    0,             // count of ids to filter
                    nullptr,       // ids array
                    GL_TRUE       // GL_TRUE to enable, GL_FALSE to disable
                );
                glDebugMessageCallback(callback::gl_debug, nullptr);
            }
        }
    }

    void check_error(i32 n) noexcept {
        i32 error = glGetError();
        while (error != GL_NO_ERROR) {
            iris::error(error_code::gl_error, std::format("glGetError() = {} {}", error, n == -1 ? 0 : n));
            error = glGetError();
        }
    }

    shader::shader(u32 gl_program) noexcept
        : gl_program(gl_program)
    {}

    scoped_texture_unit::scoped_texture_unit() noexcept {
        for (u32 i = 0; i < g_state.gl_state.max_texture_units; ++i) {
            if (g_state.gl_state.texture_unit_freelist & (1u << i)) {
                g_state.gl_state.texture_unit_freelist &= ~(1u << i);
                unit = i;
                return;
            }
        }

        iris::error(error_code::texture_units_exhausted);
    }

    u32 scoped_texture_unit::operator()() const noexcept {
        return this->unit;
    }

    scoped_texture_unit::~scoped_texture_unit() {
        g_state.gl_state.texture_unit_freelist |= (1u << unit);
    }

    object::object(u32 indices, u32 vao, u32 vbo, u32 inst_vbo, u32 ebo, struct shader shader) noexcept
        : shader(shader)
        , indices(indices)
        , vao(vao)
        , vbo(vbo)
        , inst_vbo(inst_vbo)
        , ebo(ebo)
    {}

    object::~object() {
        // glDeleteVertexArrays(1, &this->vao);
        // glDeleteBuffers(1, &this->vbo);
        // glDeleteBuffers(1, &this->ebo);
        // glDeleteBuffers(1, &this->inst_vbo);
    }

    void shader::update_uniforms() const noexcept {
        glUseProgram(this->gl_program);

        for (const auto &[name, value] : uniforms) {
            const GLint location = glGetUniformLocation(this->gl_program, name.c_str());

            if (location == -1) {
                spdlog::warn("Couldn't find uniform '{}'", name);
                continue;
            }

            std::visit([location](const auto &v) {
                using T = std::decay_t<decltype(v)>;

                if constexpr (std::is_same_v<T, f32>) {
                    glUniform1f(location, v);
                } else if constexpr (std::is_same_v<T, glm::vec2>) {
                    glUniform2fv(location, 1, glm::value_ptr(v));
                } else if constexpr (std::is_same_v<T, glm::vec3>) {
                    glUniform3fv(location, 1, glm::value_ptr(v));
                } else if constexpr (std::is_same_v<T, glm::vec4>) {
                    glUniform4fv(location, 1, glm::value_ptr(v));
                } else if constexpr (std::is_same_v<T, i32>) {
                    glUniform1i(location, v);
                } else if constexpr (std::is_same_v<T, glm::i32vec2>) {
                    glUniform2iv(location, 1, glm::value_ptr(v));
                } else if constexpr (std::is_same_v<T, glm::i32vec3>) {
                    glUniform3iv(location, 1, glm::value_ptr(v));
                } else if constexpr (std::is_same_v<T, glm::i32vec4>) {
                    glUniform4iv(location, 1, glm::value_ptr(v));
                }
            }, value);
        }
    }

    object create_object(const std::vector<float> &vertices, const std::vector<u32> &indices, shader shader, i32 stride_size, i32 draw_type) noexcept {
        u32 vao;
        u32 vbo;
        u32 inst_vbo;
        u32 ebo;

        glGenVertexArrays(1, &vao);
        glBindVertexArray(vao);

        glGenBuffers(1, &vbo);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), draw_type);

        glGenBuffers(1, &ebo);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(u32), indices.data(), draw_type);

        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, stride_size * sizeof(float), 0);

        glGenBuffers(1, &inst_vbo);
        glBindBuffer(GL_ARRAY_BUFFER, inst_vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(instance), nullptr, GL_STREAM_DRAW);

        glEnableVertexAttribArray(1);
        glEnableVertexAttribArray(2);
        glEnableVertexAttribArray(3);

        glVertexAttribDivisor(1, 1);
        glVertexAttribDivisor(2, 1);
        glVertexAttribDivisor(3, 1);

        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(instance), (void*) offsetof(instance, pos));
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(instance), (void*) offsetof(instance, size));
        glVertexAttribPointer(3, 4, GL_FLOAT, GL_FALSE, sizeof(instance), (void*) offsetof(instance, color));

        glBindVertexArray(0);

        return object(static_cast<u32>(indices.size()), vao, vbo, inst_vbo, ebo, shader);
    }

    void deinit() noexcept {}
}
