#include "assert.hpp"
#include "error.hpp"
#include "iris/runtime.hpp"
#include "spdlog/spdlog.h"
#include "state.hpp"
#include <iris/scripting.hpp>

#include <optional>
#include <string>
#include <string_view>
#include <internal/lua_headers.hpp>
#include <variant>

namespace iris::script {
    void set_active_context(context *ctx) noexcept {
        if (ctx == nullptr) {
            return;
        }
        internal::g_state.scripting_context = *ctx;
    }

    static const luaL_Reg iris_exposed_functions[] = {
        {
            "log",
            [](lua_State *st) -> int {
                std::string_view level = luaL_checkstring(st, 1);
                std::string_view msg = luaL_checkstring(st, 2);

                if (level == "info") {
                    spdlog::info("{}", msg);
                } else if (level == "warn" || level == "warning") {
                    spdlog::warn("{}", msg);
                } else if (level == "error") {
                    spdlog::error("{}", msg);
                } else if (level == "critical") {
                    spdlog::critical("{}", msg);
                } else {
                    iris::error(error_code::scripting_error, "Invalid log level for iris.log");
                }
                return 1;
            }
        },
    };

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
        context *ctx = new context{};
        ctx->state = luaL_newstate();
        luaL_openlibs(ctx->state);
        luaL_newlib(ctx->state, iris_exposed_functions);
        lua_setglobal(ctx->state, "iris");
        ctx->active = true;
        return ctx;
    }

    /// @note POPS asw
    [[nodiscard]] static variable pop_var(context *ctx) noexcept {
        if (lua_isnil(ctx->state, -1)) {
            return std::monostate {};
        }

        i32 type = lua_type(ctx->state, -1);
        if (type == LUA_TNUMBER && lua_isinteger(ctx->state, -1)) {
            i64 res = lua_tointeger(ctx->state, -1);
            lua_pop(ctx->state, 1);
            return res;
        } else if (
            type == LUA_TNUMBER && 
            lua_isnumber(ctx->state, -1) && 
            !lua_isinteger(ctx->state, -1)
        ) {
            f64 res = lua_tonumber(ctx->state, -1);
            lua_pop(ctx->state, 1);
            return res;
        } else if (lua_isstring(ctx->state, -1)) {
            std::string res = lua_tostring(ctx->state, -1);
            lua_pop(ctx->state, 1);
            return res;
        }

        return std::monostate {};
    }

    std::optional<std::vector<variable>> run(const std::string &code, context *user_provided) noexcept {
        context *ctx = choose(user_provided);
        IrisAssert(ctx->active);

        i32 base = lua_gettop(ctx->state);
        i32 res = luaL_loadstring(ctx->state, ("return " + code).c_str());

        if (res != LUA_OK) {
            lua_pop(ctx->state, 1); // try compiling without return
            res = luaL_loadstring(ctx->state, code.c_str());
        }

        if (res != LUA_OK) {
            iris::error(error_code::scripting_error, lua_tostring(ctx->state, -1));
            lua_pop(ctx->state, 1);
            return std::nullopt;
        }

        res = lua_pcall(ctx->state, 0, LUA_MULTRET, 0);

        if (res != LUA_OK) {
            iris::error(error_code::scripting_error, lua_tostring(ctx->state, -1));
            lua_pop(ctx->state, 1);
            return std::nullopt;
        }

        i32 now = lua_gettop(ctx->state);

        std::vector<variable> rets;
        rets.reserve(now - base);
        for (i32 i = base; i < now; ++i) {
            rets.push_back(pop_var(ctx));
        }
        std::reverse(rets.begin(), rets.end());
        return rets;
    }

    bool global_exists(const std::string &var, context *user_provided) noexcept {
        context *ctx = choose(user_provided);
        IrisAssert(ctx->active);

        lua_getglobal(ctx->state, var.c_str());
        if (lua_isnil(ctx->state, -1)) {
            lua_pop(ctx->state, 1);
            return false;
        }

        lua_pop(ctx->state, 1);
        return true;
    }

    static_assert(sizeof(lua_Integer) == sizeof(i64), "Lua Integer is not the same size as i64");
    static_assert(sizeof(lua_Number) == sizeof(f64), "Lua Number is not the same size as f64");

    variable get_global(const std::string &var, context *user_provided) noexcept {
        context *ctx = choose(user_provided);
        IrisAssert(ctx->active);

        lua_getglobal(ctx->state, var.c_str());
        
        return pop_var(ctx);
    }

    void free_context(context *&ctx) noexcept {
        IrisAssert(ctx != nullptr);
        IrisAssert(ctx->active);

        lua_close(ctx->state);
        ctx->active = false;
        delete ctx;
        ctx = nullptr;
    }
}
