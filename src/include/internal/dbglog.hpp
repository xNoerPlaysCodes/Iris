#pragma once

#include <string>
namespace iris::internal {
    void assertion_fail_log(std::string_view message) noexcept;
}
