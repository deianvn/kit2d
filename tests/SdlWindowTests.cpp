#include "TestSupport.hpp"

#include <iostream>

namespace {

    void push(SDL_Event event) {
        test::check(SDL_PushEvent(&event) == 1, "Could not enqueue an SDL event");
    }

    void pushSpace(Uint32 type) {
        SDL_Event event {};
        event.type = type;
        event.key.keysym.scancode = SDL_SCANCODE_SPACE;
        push(event);
    }

    void testWindowInput() {
        SDL_setenv("SDL_VIDEODRIVER", "dummy", 1);
        SDL_SetHint(SDL_HINT_RENDER_DRIVER, "software");
        kit2d::Kit kit { kit2d::Flags::INIT_VIDEO };
        kit2d::Window window {
            "SDL input test", 0, 0, 64, 32, kit2d::Flags::WINDOW_HIDDEN
        };
        int updates = 0;
        int renders = 0;
        window.onUpdate([&](float) {
            const auto& keys = window.getInput().keys;
            const auto space = kit2d::Key::Space;
            ++updates;
            test::check(keys.isPressed(space) == (updates == 1), "SDL key state was not mapped");
            test::check(keys.isJustPressed(space) == (updates == 1), "SDL key down was not mapped");
            test::check(keys.isJustReleased(space) == (updates == 2), "SDL key up was not mapped");
            if (updates == 1) {
                pushSpace(SDL_KEYUP);
            } else if (updates == 2) {
                SDL_Event quit {};
                quit.type = SDL_QUIT;
                push(quit);
            } else {
                // Bound the test even if the quit event is dropped.
                test::check(updates == 3, "SDL quit did not stop the loop");
            }
        });
        window.onRender([&](kit2d::Graphics& graphics) {
            const auto size = graphics.getOutputSize();
            test::check(size.x == 64 && size.y == 32, "Unexpected SDL framebuffer size");
            ++renders;
        });
        pushSpace(SDL_KEYDOWN);
        window.loop();
        test::check(updates == 3 && renders == 2, "SDL quit must stop presentation");
    }

}

int main() {
    try {
        testWindowInput();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
