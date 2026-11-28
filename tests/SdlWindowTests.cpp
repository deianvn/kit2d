#include "TestSupport.hpp"

#include <iostream>

namespace {

    void push(SDL_Event event) {
        test::check(SDL_PushEvent(&event), "Could not enqueue an SDL event");
    }

    void pushSpace(SDL_EventType type) {
        SDL_Event event {};
        event.type = type;
        event.key.scancode = SDL_SCANCODE_SPACE;
        push(event);
    }

    void pushTouch(SDL_EventType type) {
        SDL_Event event {};
        event.type = type;
        event.tfinger.fingerID = 1;
        event.tfinger.x = 0.25f;
        event.tfinger.y = 0.5f;
        push(event);
    }

    void testWindowInput() {
        SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");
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
            const auto& touch = window.getInput().touch();
            test::check(touch.active == (updates == 1), "SDL touch state was not mapped");
            test::check(touch.justPressed == (updates == 1), "SDL touch down was not mapped");
            test::check(touch.justReleased == (updates == 2), "SDL touch cancel was not mapped");
            if (updates <= 2)
                test::check(touch.position.x == 16 && touch.position.y == 16,
                    "SDL normalized touch position was not mapped to window coordinates");
            if (updates == 1) {
                pushSpace(SDL_EVENT_KEY_UP);
                pushTouch(SDL_EVENT_FINGER_CANCELED);
            } else if (updates == 2) {
                SDL_Event quit {};
                quit.type = SDL_EVENT_QUIT;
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
        pushSpace(SDL_EVENT_KEY_DOWN);
        pushTouch(SDL_EVENT_FINGER_DOWN);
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
