#include "TestSupport.hpp"
#include "kit2d/scene.hpp"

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

    void pushTouch(SDL_EventType type, float x = 0.25f, float dx = 0.0f) {
        SDL_Event event {};
        event.type = type;
        event.tfinger.fingerID = 1;
        event.tfinger.x = x;
        event.tfinger.dx = dx;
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


    void pushPrimary(SDL_EventType type, float x) {
        SDL_Event event {};
        event.type = type;
        event.button.button = SDL_BUTTON_LEFT;
        event.button.x = x;
        event.button.y = 16.0f;
        push(event);
    }

    void testPointerGestures() {
        SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");
        SDL_SetHint(SDL_HINT_RENDER_DRIVER, "software");
        kit2d::Kit kit { kit2d::Flags::INIT_VIDEO };
        kit2d::Window window {
            "Pointer gestures", 0, 0, 64, 32, kit2d::Flags::WINDOW_HIDDEN
        };
        kit2d::Viewport viewport { 32, 16 };
        viewport.update(64, 32);
        kit2d::PointerGesture gesture { 3.0f };
        int frame = 0;
        window.onUpdate([&](float) {
            const auto update = gesture.update(window.getInput(), viewport);
            switch (frame++) {
            case 0:
                test::check(!update.tap && !update.drag, "Mouse down should only start tracking");
                pushPrimary(SDL_EVENT_MOUSE_BUTTON_UP, 20.0f);
                break;
            case 1:
                test::check(update.tap && update.tap->start == kit2d::Vec2 { 8, 8 } &&
                    update.tap->end == kit2d::Vec2 { 10, 8 }, "Mouse release should return a tap in world coordinates");
                pushTouch(SDL_EVENT_FINGER_DOWN);
                break;
            case 2:
                test::check(!update.tap && !update.drag, "Touch down should only start tracking");
                pushTouch(SDL_EVENT_FINGER_MOTION, 0.375f, 0.125f);
                break;
            case 3:
                test::check(!update.tap && update.drag && update.drag->start == kit2d::Vec2 { 8, 8 } &&
                    update.drag->movement == kit2d::Vec2 { 4, 0 }, "A drag should start when the threshold is crossed");
                pushTouch(SDL_EVENT_FINGER_MOTION, 0.25f, -0.125f);
                pushTouch(SDL_EVENT_FINGER_UP);
                break;
            case 4:
                test::check(!update.tap && update.drag && update.drag->movement == kit2d::Vec2 { -4, 0 },
                    "Releasing a drag at its origin should not emit a tap");
                pushTouch(SDL_EVENT_FINGER_DOWN);
                pushTouch(SDL_EVENT_FINGER_UP);
                break;
            case 5:
                test::check(update.tap && !update.drag, "A complete tap may occur within one frame");
                window.close();
                break;
            default:
                throw std::runtime_error { "Pointer gesture test did not stop" };
            }
        });
        pushPrimary(SDL_EVENT_MOUSE_BUTTON_DOWN, 16.0f);
        window.loop();
        test::check(frame == 6, "All pointer gesture frames should have run");
    }

}

int main() {
    try {
        testWindowInput();
        testPointerGestures();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
