#include <glm/glm.hpp>
#include "iris/graphics/rendering.hpp"
#include "iris/graphics/windowing.hpp"
#include "iris/io/io.hpp"
#include "iris/scripting.hpp"
#include "iris/types.hpp"
#include <iris/runtime.hpp>

void iris_main(const iris_main_arguments &) {
    auto init_data = iris::init();

    iris::window window = { "Iris — Core Window Test", { 800, 600 } };
    iris::renderer renderer(window);

    iris::script::context *ctx = iris::script::create_context();
    iris::script::set_active_context(ctx);

    iris::script::run(R"(
print("Hello, Lua")
for i = 1, 5 do
    print("Numero: " .. i)
end
)", nullptr);

    while (window.running()) {
        window.poll_events();
        renderer.begin_frame();
        renderer.clear();
        {
            renderer.draw_rectangle({ 20, 20 }, { 240, 240 }, { 255, 255, 255, 255 });
        }
        renderer.end_frame();
        window.swap_buffers();
    }

    iris::script::set_active_context(nullptr);
    iris::script::free_context(ctx);
}

IrisPlatformGlue
