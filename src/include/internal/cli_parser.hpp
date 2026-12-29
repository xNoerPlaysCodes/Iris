#pragma once

#include "nutils/types.hpp"
#include <string>
#include <vector>

namespace iris::internal {
    struct cli_argument {
        std::string arg;
        std::string value;
    };

    [[nodiscard]] std::vector<cli_argument> parse_cli(i32 argc, char *argv[]) noexcept;
}
