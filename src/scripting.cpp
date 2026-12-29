#include "assert.hpp"
#include "error.hpp"
#include "iris/runtime.hpp"
#include "state.hpp"
#include <iris/scripting.hpp>

#include <string_view>
#include <internal/lua_headers.hpp>

namespace iris::script {
    void set_active_context(context *ctx) noexcept {
        if (ctx == nullptr) {
            return;
        }
        internal::g_state.scripting_context = *ctx;
    }

    static std::optional<context> ctx = std::nullopt;

    static context* choose(context *user_provided) noexcept {
        if (user_provided != nullptr) {
            return user_provided;
        }
        if (internal::g_state.scripting_context.has_value()) {
            return &internal::g_state.scripting_context.value();
        }

        iris::error(error_code::no_valid_scripting_context, "Neither user provided context nor globally stored scripting context was non-null");
        iris::crash("Fatal Error");
    }

    context* create_context() noexcept {
        ctx = context{};
        ctx->state = luaL_newstate();
        luaL_openlibs(ctx->state);
        ctx->active = true;
        return &ctx.value();
    }

    void run(const std::string &code, context *user_provided) noexcept {
        context *ctx = choose(user_provided);
        IrisAssert(ctx->active);

        if (luaL_dostring(ctx->state, code.data()) != LUA_OK) {
            iris::error(error_code::scripting_error, lua_tostring(ctx->state, -1));
        } 
    }

    void free_context(context *ctx) noexcept {
        IrisAssert(ctx->active);

        lua_close(ctx->state);
        ctx->active = false;
    }
}
