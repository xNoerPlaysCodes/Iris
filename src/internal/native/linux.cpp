#include <cstddef>
#include <exception>
#include <fstream>
#include <native.hpp>
#include <string>
#include <gl.h>

#include <iris/runtime.hpp>
#include <string>
#include <format>

namespace iris::gl {
    void init() noexcept {
        glewExperimental = true;
        GLenum err = glewInit();

        if (err == GLEW_ERROR_NO_GLX_DISPLAY) err = GLEW_OK;

        if (err != GLEW_OK) {
            iris::crash(
                std::format(
                    "OpenGL function loading failed — glewInit failed: {}",
                    reinterpret_cast<const char*>(glewGetErrorString(err))
                )
            );
        }
    }
}

namespace iris::native {
    void init() noexcept {}
    void terminate() noexcept {
        std::terminate();
    }

    bool keyboard_connected() noexcept {
        return false;
    }

    bool mouse_connected() noexcept {
        return false;
    }

    bool touch_connected() noexcept {
        return false;
    }

    std::string device_name() noexcept {
        std::ifstream file("/sys/devices/virtual/dmi/id/product_name");
        std::string name;
        if (!std::getline(file, name)) return {};
        return name;
    }

    std::string processor_name() noexcept {
        const char *cmd = "cat /proc/cpuinfo | grep 'model name' | sed 's/^model name[[:space:]]*:[[:space:]]*//'";
        FILE *pipe = popen(cmd, "r");
        char buf[512];
        fgets(buf, 512, pipe);
        pclose(pipe);
        std::string result = buf;
        result.erase(std::remove(result.begin(), result.end(), '\n'), result.end());
        return result;
    }

    glm::ivec2 screen_resolution() noexcept {
        return { 0, 0 };
    }

    std::string_view pretty_name() noexcept {
        return "Linux";
    }
}
