#include "cli_parser.hpp"
#include "crash_handler.hpp"
#include "error.hpp"
#include "native.hpp"
#include "spdlog/spdlog.h"
#include "utilities.hpp"
#include <iris/platform_macros.hpp>
#include <cstddef>
#include <iostream>
#include <iris/runtime.hpp>
#include <string>
#include <state.hpp>
#include <assert.hpp>
#include <fstream> // DO NOT REMOVE THIS
#include <nutils/types.hpp>

namespace {
    struct cli_flags {
        bool fast_startup = false;
        bool no_input_capability_check = false;

        static cli_flags from(const std::vector<iris::internal::cli_argument> &args) noexcept {
            cli_flags flags;
#define Iris_Args \
    X(fast-startup, "Enables fast-startup by disabling some startup checks\n", flags.fast_startup, true) \
    X(no-input-capability-check, "Disables startup input capabilities check (returns false on everything)\n", flags.no_input_capability_check, true)

            for (auto &arg : args) {
#define STRX(x) #x
#define STR(x) STRX(x)
#define X(a, b, c, d)  << "    " << "--" << STR(a) << ": " << b
                if (arg.arg == "help") {
                    std::cout << "Usage: executable [options...] [values...]\n\n"
                            << "Valid Options:\n"
                    Iris_Args;
                    std::exit(0);
                }
#undef X
#define X(a, b, c, d) else if (arg.arg == STR(a)) { c = d; }
                Iris_Args
#undef X
#undef STR
#undef STRX
#undef Iris_Args
            }

            return flags;
        }
    };
}

namespace iris {
    namespace detail {
        void init_set_arguments(int argc, char **argv) noexcept {
            if (!internal::g_state.args) {
                internal::g_state.args = internal::parse_cli(argc, argv);
            }
        }

        void pre_main() noexcept {
            static bool ran = false;
            if (ran) return;
            ran = true;
            native::init();
            spdlog::set_pattern("[%H:%M:%S] [%^%l%$] %v");
#ifdef Iris_Debug
            spdlog::set_level(spdlog::level::trace);
#else
            spdlog::set_level(spdlog::level::info);
#endif
            spdlog::flush_on(spdlog::level::trace);
        }
    }
    platform_info init(i32 argc, char *argv[]) noexcept {
        detail::pre_main();

        if (internal::g_state.initialized) {
            iris::error(error_code::already_initialized, "iris::init() called more than once");
            std::exit(1);
        }

        internal::g_state.initialized = true;

        if (argc > 0) {
            IrisAssert(argv != nullptr);
        }

        util::timer_t timer;
        if (!internal::g_state.args) {
            internal::g_state.args = internal::parse_cli(argc, argv);
        }
        
        if (argc == 0 && !internal::g_state.args) {
            spdlog::warn("Not very good");
        }

        cli_flags flags = cli_flags::from(*internal::g_state.args);
        u32 capabilities = 0;
        if (!flags.no_input_capability_check) {
            if (native::keyboard_connected()) {
                capabilities |= iris::platform_info::cap_keyboard;
            } else if (native::mouse_connected()) {
                capabilities |= iris::platform_info::cap_mouse;
            } else if (native::touch_connected()) {
                capabilities |= iris::platform_info::cap_touch;
            }
        }
        platform_info ret = {
            .screen_resolution = native::screen_resolution(),
            .cpus = std::thread::hardware_concurrency(),
            .capabilities = capabilities,
            .device_name = flags.fast_startup ? "Checking disabled due to Fast Startup" : native::device_name(),
            .processor = native::processor_name(),
            .pretty_name = fmt::format("{} — {} ({})", ret.device_name, ret.processor, ret.cpus),
        };

        // Capture initialization time
        timer.stop();
        
        spdlog::debug("Device: {}", ret.device_name);
        spdlog::debug("Processor: {} ({})", ret.processor, ret.cpus);
        spdlog::debug("Pretty Name: {}", ret.pretty_name);
        spdlog::debug("Screen Resolution: {}x{}", 
            ret.screen_resolution.x,
            ret.screen_resolution.y
        );
        spdlog::debug("Capabilities:");
        spdlog::debug("  Keyboard: {}", static_cast<bool>(ret.capabilities & iris::platform_info::cap_keyboard));
        spdlog::debug("  Mouse: {}", static_cast<bool>(ret.capabilities & iris::platform_info::cap_mouse));
        spdlog::debug("  Touch: {}", static_cast<bool>(ret.capabilities & iris::platform_info::cap_touch));

        spdlog::debug("Initialized platform layer in {}", timer.to_str());

        internal::g_state.init_timer.start();

        return ret;
    }

    void hook_log(log_hook hook) noexcept {
        internal::g_state.log_hook = hook;
        iris::error(error_code::unimplemented);
    }

    void hook_error(error_hook hook) noexcept {
        internal::g_state.error_hook = hook;
    }

    void crash(const std::string &message) noexcept {
        internal::crash(message);
        native::terminate();
    }

    void deinit() noexcept {
        gl::deinit();
        internal::g_state = {};
    }
}

#ifdef Iris_Platform_Android
#include <sys/stat.h>
extern android_app *g_android_app;

namespace iris::detail {
    void android_setup(android_app *app) noexcept {
        g_android_app = app;
        app->onAppCmd = [](android_app *, int32_t) {};
            ANativeActivity_setWindowFlags(app->activity,
            0, 0);
        while (app->window == nullptr) {
            int events;
            android_poll_source *src;
            ALooper_pollOnce(100, nullptr, &events, (void**)&src);
            if (src != nullptr) src->process(app, src);
            if (app->destroyRequested) return;
        }

        AAssetManager* mgr = app->activity->assetManager; 
        std::string internal = std::string(app->activity->internalDataPath) + "/"; 
        std::filesystem::create_directories(internal + "resources"); 
        AAssetDir* dir = AAssetManager_openDir(mgr, "resources"); 
        const char* filename; 
        while ((filename = AAssetDir_getNextFileName(dir)) != nullptr) { 
            std::string src_path = std::string("resources/") + filename; 
            std::string dst_path = internal + "resources/" + filename; 
            AAsset* asset = AAssetManager_open(mgr, src_path.c_str(), AASSET_MODE_BUFFER); 
            if (!asset) continue; 
            size_t size = AAsset_getLength(asset); 
            std::vector<uint8_t> buf(size); 
            AAsset_read(asset, buf.data(), size); 
            AAsset_close(asset); 
            std::ofstream f(dst_path, std::ios::binary); 
            f.write((char*)buf.data(), size); 
        }

        // User code
        iris::detail::pre_main();
        char *args[] = { (char*) "program", nullptr };
        iris::detail::init_set_arguments(0, args);
        iris_main({
            .root = std::filesystem::path(std::format("{}/", g_android_app->activity->internalDataPath)),
        });
    }
}
#endif
