#pragma once

#include "nutils/types.hpp"
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace iris::script {
    /// @brief An owning handle over a scripting context
    struct context;

    /// @brief Set active context
    /// @param ctx nullptr to reset
    void set_active_context(context *ctx) noexcept;

    /// @brief Create a scripting context
    [[nodiscard]] context* create_context() noexcept;
    
    using variable = std::variant<
        std::monostate,
        std::string,
        i64,
        f64
    >;
 
    /// @brief Run code in a context
    /// @param ctx Attempt to use default context if nullptr
    std::optional<std::vector<variable>> run(const std::string &code, context *ctx = nullptr) noexcept;

    /// @brief Return true if global exists
    /// @note Does not ensure type convertability
    [[nodiscard]] bool global_exists(const std::string &var, context *ctx = nullptr) noexcept;

    /// @brief Get a global if compatible type and exists
    [[nodiscard]] variable get_global(const std::string &var, context *ctx = nullptr) noexcept;

    /// @brief Free context
    /// @param ctx Non-null
    void free_context(context *&ctx) noexcept;
    
    /// @brief An owning view over a scripting context
    /// @note Scoped
    struct scoped_context {
    private:
        context *ctx = nullptr;
        bool active = false;
    public:
        constexpr operator context*() const noexcept {
            return ctx;
        }

        constexpr context* view() const noexcept {
            return ctx;
        }

        constexpr void set_active(bool state = true) noexcept {
            active = state;
            set_active_context(ctx);
        }

        constexpr scoped_context() noexcept {
            ctx = create_context();
        }

        constexpr scoped_context(context *ctx) noexcept
            : ctx(ctx)
        {}

        constexpr ~scoped_context() {
            if (active) {
                set_active_context(nullptr);
            }
            free_context(ctx);
        }
    };
}
