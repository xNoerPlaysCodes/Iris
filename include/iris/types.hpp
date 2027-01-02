#pragma once

#include "nutils/types.hpp"
#include "glm/detail/qualifier.hpp"

namespace iris {
    /// @brief RGBA Color (4 u8s, 0 to 255)
    using rgba_color = glm::vec<4, u8>;

    /// @brief RGB Color (3 u8s, 0 to 255)
    using rgb_color = glm::vec<3, u8>;
}
