#include <iris/scripting.hpp>

extern "C" struct lua_State;

namespace iris::script {
    struct context {
        lua_State *state;
        bool active = false;
    };
}
