#pragma once

#include <string>

namespace iris::script {
    struct context;

    /// @brief Set active context
    /// @param ctx nullptr to reset
    void set_active_context(context *ctx) noexcept;

    /// @brief Create a scripting context
    context* create_context() noexcept;
 
    /// @brief Run code in a context
    /// @param ctx Attempt to use default context if nullptr
    void run(const std::string &code, context *ctx = nullptr) noexcept;

    /// @brief Free context
    void free_context(context *ctx) noexcept;
}
