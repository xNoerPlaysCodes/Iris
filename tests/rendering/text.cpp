#include <glm/glm.hpp>
#include "iris/graphics/rendering.hpp"
#include "iris/core/asset_manager.hpp"
#include "iris/graphics/windowing.hpp"
#include <iris/platform_macros.hpp>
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

    std::filesystem::path root = args.root;
    if constexpr (iris::platform::desktop) {
        root = root / "bin";
    }
    am.load_font(root / "resources" / "sample.ttf", 24.f, "font");
    auto font_o = am.font("font");

    if (!font_o.has_value()) {
        iris::crash("Sample font not found");
    }

    iris::font &font = font_o->get();

    font.atlas = renderer.load_texture(font.bitmap);

    while (window.running()) {
        if (!window.visible_surface()) {
            window.poll_events(); // Bro you forgor this :skull:
            std::this_thread::sleep_for(std::chrono::milliseconds(16));
            continue;
        }

        renderer.begin_frame();
        renderer.clear();
        {
            renderer.draw_text({ 240, 240 }, "Hello, Iris", font, 24.f);
            static glm::vec2 input_pos = { 0, 0 };
            if constexpr (iris::platform::desktop) {
                input_pos = window.cursor_pos();
            } else if constexpr (iris::platform::mobile) {
                input_pos = window.touch_points().size() > 0 ? window.touch_points().at(0) : input_pos;
            }
            renderer.draw_rectangle(input_pos, { 32, 32 }, { 255, 255, 255, 255 });
        }
        renderer.draw_fps();
        renderer.end_frame();
        window.poll_events();
        window.swap_buffers();
    }
}

IrisPlatformGlue
