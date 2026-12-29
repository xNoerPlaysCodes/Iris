#include "error.hpp"
#include <dbglog.hpp>

namespace iris::internal {
    void assertion_fail_log(std::string_view message) noexcept {
        iris::error(error_code::assertion_failure, fmt::format("{}", message));
    }
}
