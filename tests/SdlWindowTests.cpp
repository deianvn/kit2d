#include "kit2d/platform/Backend.hpp"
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
            test::check(touch.canceled == (updates == 2), "SDL cancellation state was lost");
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

    void testApplicationLoop() {
        using namespace kit2d;
        SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");
        SDL_SetHint(SDL_HINT_RENDER_DRIVER, "software");
        Kit kit { Flags::INIT_VIDEO };
        Window window { WindowConfig {"App input", 800, 600, false, true} };
        Graphics graphics;
        graphics.setLogicalSize(400, 200);
        window.pollEvents();
        pushPrimary(SDL_EVENT_MOUSE_BUTTON_DOWN, 60);
        pushPrimary(SDL_EVENT_MOUSE_BUTTON_UP, 60);
        SDL_Event key {};
        key.type = SDL_EVENT_KEY_DOWN;
        key.key.scancode = SDL_SCANCODE_1;
        key.key.key = SDLK_1;
        key.key.mod = SDL_KMOD_SHIFT;
        push(key);
        auto frame = window.pollEvents(MouseMode::EmulateTouch);
        test::check(frame.pointerEvents.size() == 2, "Expected both edges of a click");
        const auto& down = std::get<TouchEvent>(frame.pointerEvents.front());
        test::check(down.fromMouse && down.phase == TouchPhase::Down && down.x == 30 && down.y == -42,
                    "Mouse gestures must use letterboxed logical coordinates");
        test::check(std::get<TouchEvent>(frame.pointerEvents.back()).phase == TouchPhase::Up,
                    "Click release was lost");
        test::check(std::get<KeyEvent>(frame.controls.at(0)).text == '!', "Expected shifted text");
        test::check(window.getInput().keys.isPressed(Key::Num1), "Polling must update the snapshot too");
        auto texture = Texture::streaming(4, 4, TextureFilter::Nearest);
        const std::uint8_t pixels[4 * 4 * 4] {};
        texture.updateRgba(pixels, 4 * 4);
        const std::uint8_t patch[2 * 2 * 4] {
            10, 100, 200, 255, 20, 110, 210, 255,
            30, 120, 220, 255, 40, 130, 230, 255
        };
        texture.updateRgbaRegion({1, 1, 2, 2}, patch, 2 * 4);
        bool outOfBoundsRejected = false;
        try {
            texture.updateRgbaRegion({3, 3, 2, 2}, patch, 2 * 4);
        } catch (const std::invalid_argument&) {
            outOfBoundsRejected = true;
        }
        test::check(outOfBoundsRejected, "Out-of-bounds partial texture update must be rejected");
        texture.setFilter(TextureFilter::Linear);
        graphics.draw(TextureView(texture, {1, 1, 2, 2}), {10, 10, 100, 100});
        graphics.present();
    }

    void testEdgesAndCancellation() {
        using namespace kit2d;
        Input input;
        platform::InputWriter writer(input);
        writer.setKeyPressed(Key::A, true);
        writer.setKeyPressed(Key::A, true, true);
        writer.setKeyPressed(Key::A, false);
        writer.setKeyPressed(Key::A, false);
        test::check(input.keys.isJustPressed(Key::A) && input.keys.isJustReleased(Key::A),
            "Repeats and duplicate releases must preserve both frame edges");
        writer.setMousePressed(MouseButton::Primary, true);
        writer.setMousePressed(MouseButton::Primary, true);
        test::check(input.mouse.isJustPressed(MouseButton::Primary), "Mouse press was overwritten");
        writer.setControllerConnected(0, true);
        writer.setControllerPressed(0, ControllerButton::A, true);
        writer.setControllerPressed(0, ControllerButton::A, true);
        test::check(input.controller(0).isJustPressed(ControllerButton::A), "Controller press was overwritten");
        writer.setKeyPressed(Key::Count, true);
        writer.setMousePressed(MouseButton::Count, true);
        writer.setControllerPressed(0, ControllerButton::Count, true);
        test::check(!input.keys.isPressed(static_cast<Key>(255)) &&
            !input.mouse.isJustReleased(MouseButton::Count) &&
            !input.controller(0).isJustPressed(ControllerButton::Count), "Invalid codes must be ignored");
        Viewport viewport { 32, 32 };
        viewport.update(32, 32);
        PointerGesture gesture;
        writer.touchDown(2, 5, 5);
        gesture.update(input, viewport);
        writer.touchCancel(2, 5, 5, 0, 0);
        auto canceled = gesture.update(input, viewport);
        test::check(!canceled.tap && !canceled.drag, "Cancellation must reset the gesture");
    }

}

int main() {
    try {
        testEdgesAndCancellation();
        testWindowInput();
        testPointerGestures();
        testApplicationLoop();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
