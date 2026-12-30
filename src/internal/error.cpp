#include "iris/runtime.hpp"
#include "internal/native.hpp"
#include "state.hpp"
#include <error.hpp>
#include <string>

namespace iris {
    void error(iris::error_code ec, const std::string &msg) noexcept {
        // error_handling_error = shit is FUCKED
        if (ec == error_code::error_handling_error) {
            spdlog::critical("An error occurred while handling the previous error, crashing without any further messages ({} deep)", internal::g_state.crash_handlers);
            native::terminate();
        }

        if (internal::g_state.crash_handlers > 1) {
            error(error_code::error_handling_error);
        }

        if (auto hook = internal::g_state.error_hook; hook != nullptr) {
            if (hook(ec, msg) == dont_log) {
                return;
            }
        }

        std::string additional = msg.empty() ? "" : " — " + msg;
        spdlog::error("An error occurred: {}{}", detail::error_code_to_string(ec), additional);
    }
}
