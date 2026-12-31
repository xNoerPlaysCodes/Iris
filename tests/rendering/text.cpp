#include <glm/glm.hpp>
#include "iris/graphics/rendering.hpp"
#include "iris/core/asset_manager.hpp"
#include "iris/graphics/windowing.hpp"
#include "iris/io/io.hpp"
#include "iris/types.hpp"
#include <chrono>
#include <thread>
#include <iris/runtime.hpp>
#include <iostream>

void iris_main(const iris_main_arguments &args) {
    auto init_data = iris::init();

    iris::window window = { "Iris — Text Rendering Test", { 800, 600 } };
    iris::renderer renderer(window);
    iris::asset_manager am;

    am.load_font(args.root / "bin" / "resources" / "sample.ttf", 24.f, "font");
    auto font_o = am.font("font");

    if (!font_o.has_value()) {
        iris::crash("Sample font not found");
    }

    iris::font &font = font_o->get();

    font.atlas = renderer.load_texture(font.bitmap);

    while (window.running()) {
        if (!window.visible_surface()) {
            std::cout << "Not visible\n";
            window.poll_events(); // Bro you forgor this :skull:
            std::this_thread::sleep_for(std::chrono::milliseconds(16));
            continue;
        }

        renderer.begin_frame();
        renderer.clear();
        {
            renderer.draw_text({ 240, 240 }, "Hello, Iris", font, 24.f);
            renderer.draw_rectangle(window.cursor_pos(), { 10, 10 }, { 255, 255, 255, 255 });
        }
        renderer.draw_fps();
        renderer.end_frame();
        window.poll_events();
        window.swap_buffers();
    }
}

IrisPlatformGlue
