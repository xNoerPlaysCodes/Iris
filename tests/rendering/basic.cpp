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

    iris::window window = { "Iris — Basic Rendering Test", { 800, 600 } };
    iris::renderer renderer(window);
    iris::asset_manager am;

    std::filesystem::path root = args.root;
    if constexpr (iris::platform::desktop) {
        root = root / "bin";
    }
    am.load_image(root / "resources" / "sample.jpeg", "sample");
    auto sample = am.image("sample");

    if (!sample.has_value()) {
        iris::crash("Sample image not found");
    }

    iris::texture tx = renderer.load_texture(sample->get());
    auto frame_start = std::chrono::steady_clock::now();

    while (window.running()) {
        auto frame_now = std::chrono::steady_clock::now();
        auto dt = std::chrono::duration<f64>(
            frame_now - frame_start
        ).count();
        frame_start = std::chrono::steady_clock::now();
        dt = std::min(dt, 0.1);

        if (!window.visible_surface()) {
            window.poll_events(); // Bro you forgor this :skull:
            std::this_thread::sleep_for(std::chrono::milliseconds(16));
            continue;
        }

        renderer.begin_frame();
        renderer.clear();
        {
            static glm::vec2 pos = { 256, 256 };
            renderer.draw_rectangle({ 0, 700 }, { 256, 256 }, { 255, 0, 255, 255 });
            renderer.draw_rectangle(pos, { 256, 256 }, tx);
            renderer.draw_rectangle({ 0, 300 }, { 256, 256 }, { 255, 0, 255, 255 });
            f32 speed = 4.f;
            if (window.key_state(iris::io::key::w).down()) {
                pos.y -= 60.f * dt * speed;
            }
            if (window.key_state(iris::io::key::s).down()) {
                pos.y += 60.f * dt * speed;
            }
            if (window.key_state(iris::io::key::a).down()) {
                pos.x -= 60.f * dt * speed;
            }
            if (window.key_state(iris::io::key::d).down()) {
                pos.x += 60.f * dt * speed;
            }
        }
        renderer.end_frame();
        window.poll_events();
        window.swap_buffers();
        frame_now = std::chrono::steady_clock::now();
    }
}

IrisPlatformGlue
