#include <glm/glm.hpp>
#include "glm/fwd.hpp"
#include "iris/core/asset_manager.hpp"
#include "iris/graphics/rendering.hpp"
#include "iris/graphics/windowing.hpp"
#include "iris/scripting.hpp"
#include <iris/runtime.hpp>
#include <iris/platform_macros.hpp>

glm::f64vec2 get_position(glm::f64vec2 viewport_size) noexcept {
    auto rets = iris::script::run(fmt::format("get_position({}, {})", viewport_size.x, viewport_size.y));
    if (!rets) {
        iris::crash("Expected return value");
    }

    if (rets->size() != 2) {
        iris::crash("Expected atmost and atleast 2 return values");
    }

    for (auto &elm : *rets) {
        if (std::holds_alternative<std::monostate>(elm)) {
            iris::crash("Return value was NIL (one of them)");
        }
        if (!std::holds_alternative<f64>(elm)) {
            iris::crash("Expected return values to all be f64");
        }
    }

    return { std::get<f64>(rets->at(0)), std::get<f64>(rets->at(1)) };
}

void iris_main(const iris_main_arguments &args) {
    auto init_data = iris::init();

    iris::window window = { "Iris — Scripting DVD Square Test", { 800, 600 } };
    iris::renderer renderer(window);
    iris::asset_manager am;
    std::filesystem::path root = args.root;
    if constexpr (iris::platform::desktop) {
        root = root / "bin";
    }
    am.load_image(root / "resources" / "dvd.png", "dvdlogo");
    if (!am.image("dvdlogo")) {
        iris::crash("Failed to load image");
    }
    auto dvdlogo = renderer.load_texture(*am.image("dvdlogo"));
    if (!dvdlogo.valid()) {
        iris::crash("Failed to load texture");
    }

    iris::script::scoped_context ctx = iris::script::create_context();
    ctx.set_active();

    iris::script::run(R"(
x = 0.0
y = 0.0
speed_x = 5.0
speed_y = 5.0
function get_position(vp_x, vp_y)
    x = x + speed_x
    y = y + speed_y
    if (x + 240) >= vp_x or x <= 0 then
        speed_x = -speed_x
    end
    if (y + 240) >= vp_y or y <= 0 then
        speed_y = -speed_y
    end
    return tonumber(x), tonumber(y)
end
)", nullptr);

    while (window.running()) {
        window.poll_events();
        renderer.begin_frame();
        renderer.clear();
        {
            renderer.draw_rectangle(get_position(renderer.viewport_size()), { 240, 240 }, dvdlogo);
        }
        renderer.end_frame();
        window.swap_buffers();
    }
}

IrisPlatformGlue
