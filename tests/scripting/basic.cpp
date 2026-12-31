#include <glm/glm.hpp>
#include "iris/graphics/rendering.hpp"
#include "iris/graphics/windowing.hpp"
#include "iris/scripting.hpp"
#include <iris/runtime.hpp>
#include <string_view>

i64 get_thing(std::string_view thing) noexcept {
    auto rets = iris::script::run(fmt::format("get_thing(\"{}\")", thing));
    if (!rets) {
        spdlog::error("Fucked");
        return 0;
    }
    iris::script::variable res = rets->at(0);
    return std::get<i64>(res);
}

void iris_main(const iris_main_arguments &) {
    auto init_data = iris::init();

    iris::window window = { "Iris — Basic Scripting Test", { 800, 600 } };
    iris::renderer renderer(window);

    iris::script::scoped_context ctx = iris::script::create_context();
    ctx.set_active();

    iris::script::run(R"(
counter = 0
function get_thing(thing)
    iris.log("info", "(LUA) I got called with: " .. thing)
    counter = counter + 1
    iris.log("info", "(LUA) I'll return: " .. counter);
    return counter
end
)", nullptr);

    spdlog::info("C++ wrapper for Lua function returns: {}", get_thing("Hi"));

    // while (window.running()) {
    //     window.poll_events();
    //     renderer.begin_frame();
    //     renderer.clear();
    //     {
    //         renderer.draw_rectangle({ 20, 20 }, { 240, 240 }, { 255, 255, 255, 255 });
    //     }
    //     renderer.end_frame();
    //     window.swap_buffers();
    // }
}

IrisPlatformGlue
