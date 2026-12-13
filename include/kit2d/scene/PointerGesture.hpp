#ifndef KIT2D_SCENE_POINTER_GESTURE_HPP
#define KIT2D_SCENE_POINTER_GESTURE_HPP

#include <kit2d/core/Input.hpp>
#include <kit2d/scene/Viewport.hpp>

#include <cstddef>
#include <optional>

namespace kit2d {

    struct PointerTap {
        Vec2 start, end;
    };

    class PointerGesture {
    public:
        struct Drag {
            Vec2 start, movement;
        };

        struct Update {
            std::optional<PointerTap> tap;
            std::optional<Drag> drag;
        };

        // The drag threshold and all returned positions are in viewport world units.
        explicit PointerGesture(float dragThreshold = 6.0f)
            : dragThresholdSquared(dragThreshold * dragThreshold) {}

        void reset() { press.reset(); }

        // Call once per input frame. A drag cannot become a tap again before release.
        Update update(const Input& input, const Viewport& viewport) {
            auto source = press ? press->source : mouse;
            if (!press) {
                for (std::size_t i = 0; i < mouse; ++i) {
                    if (input.touch(i).justPressed) {
                        source = i;
                        break;
                    }
                    // Suppress mouse events synthesized from touches.
                    if (input.touch(i).active || input.touch(i).justReleased)
                        source = i;
                }
            }

            const auto* touch = source == mouse ? nullptr : &input.touch(source);
            if (touch && touch->canceled) {
                reset();
                return {};
            }
            constexpr auto primary = MouseButton::Primary;
            const auto position = touch ? touch->position : input.mouse.position;
            const bool pressed = touch ? touch->justPressed : input.mouse.isJustPressed(primary);
            const bool held = touch ? touch->active : input.mouse.isPressed(primary);
            const bool released = touch ? touch->justReleased : input.mouse.isJustReleased(primary);
            if (!press && !pressed)
                return {};
            if (!held && !released) {
                reset();
                return {};
            }

            const auto toWorld = [&](Point point) {
                return viewport.unproject({ static_cast<float>(point.x), static_cast<float>(point.y) });
            };
            const auto point = toWorld(position);
            if (pressed) {
                // Input can report the press and release together after movement.
                const auto delta = touch ? touch->delta : (released ? input.mouse.delta : Point {});
                const auto start = toWorld({ position.x - delta.x, position.y - delta.y });
                press = Press { source, start, start };
            }

            Update result;
            if (press->dragged || (point - press->start).lengthSq() > dragThresholdSquared) {
                result.drag = Drag { press->start, point - press->previous };
                press->dragged = true;
                press->previous = point;
            }
            if (released) {
                if (!press->dragged)
                    result.tap = PointerTap { press->start, point };
                reset();
            }
            return result;
        }

    private:
        static constexpr auto mouse = Input::maxTouches;

        struct Press {
            std::size_t source;
            Vec2 start, previous;
            bool dragged { false };
        };

        float dragThresholdSquared;
        std::optional<Press> press;
    };

}

#endif
