#include "../../include/kit2d/core/Input.hpp"
#include "kit2d/core/Events.hpp"

#include <algorithm>
#include <stdexcept>

namespace {

    template <typename T> std::size_t index(T value) {
        return static_cast<std::size_t>(value);
    }

}

namespace kit2d {

    Key TextInput::commandKey(const KeyEvent& event, bool editing) {
        if (!event.pressed) return Key::Unknown;
        if (!editing) return event.repeat ? Key::Unknown : event.key;
        if (event.key == Key::Backspace) {
            backspacePressed = true;
            return Key::Unknown;
        }
        if (event.text) {
            typedChars.push_back(event.text);
            return Key::Unknown;
        }
        if (event.repeat) return Key::Unknown;
        switch (event.key) {
        case Key::Tab: return Key::Down;
        case Key::Enter: case Key::KeypadEnter: case Key::Select:
        case Key::Escape: case Key::Back:
        case Key::Up: case Key::Down: case Key::Left: case Key::Right: return event.key;
        default: return Key::Unknown;
        }
    }

    bool Keyboard::isPressed(Key key) const {
        return key != Key::Unknown && index(key) < pressed.size() && pressed[index(key)];
    }

    bool Keyboard::isJustPressed(Key key) const {
        return key != Key::Unknown && index(key) < pressed.size() && justPressed[index(key)];
    }

    bool Keyboard::isJustReleased(Key key) const {
        return key != Key::Unknown && index(key) < pressed.size() && justReleased[index(key)];
    }

    void Keyboard::beginFrame() {
        justPressed.fill(false);
        justReleased.fill(false);
    }

    void Keyboard::setPressed(Key key, bool isPressed, bool repeated) {
        if (key == Key::Unknown || index(key) >= pressed.size())
            return;
        const auto keyIndex = index(key);
        if (isPressed) {
            justPressed[keyIndex] |= !pressed[keyIndex] && !repeated;
            pressed[keyIndex] = true;
        } else {
            justReleased[keyIndex] |= pressed[keyIndex];
            pressed[keyIndex] = false;
        }
    }

    bool Mouse::isPressed(MouseButton button) const {
        return index(button) < pressed.size() && pressed[index(button)];
    }

    bool Mouse::isJustPressed(MouseButton button) const {
        return index(button) < pressed.size() && justPressed[index(button)];
    }

    bool Mouse::isJustReleased(MouseButton button) const {
        return index(button) < pressed.size() && justReleased[index(button)];
    }

    void Mouse::beginFrame() {
        delta = {};
        scrollX = 0;
        scrollY = 0;
        justPressed.fill(false);
        justReleased.fill(false);
    }

    void Mouse::moveTo(int x, int y, int deltaX, int deltaY) {
        position = { x, y };
        delta.x += deltaX;
        delta.y += deltaY;
    }

    void Mouse::setPressed(MouseButton button, bool isPressed) {
        const auto buttonIndex = index(button);
        if (buttonIndex >= pressed.size())
            return;
        if (isPressed) {
            justPressed[buttonIndex] |= !pressed[buttonIndex];
            pressed[buttonIndex] = true;
        } else {
            justReleased[buttonIndex] |= pressed[buttonIndex];
            pressed[buttonIndex] = false;
        }
    }

    bool Controller::isConnected() const {
        return connected;
    }

    bool Controller::isPressed(ControllerButton button) const {
        return index(button) < pressed.size() && pressed[index(button)];
    }

    bool Controller::isJustPressed(ControllerButton button) const {
        return index(button) < pressed.size() && justPressed[index(button)];
    }

    bool Controller::isJustReleased(ControllerButton button) const {
        return index(button) < pressed.size() && justReleased[index(button)];
    }

    void Controller::beginFrame() {
        justPressed.fill(false);
        justReleased.fill(false);
    }

    void Controller::setConnected(bool isConnected) {
        connected = isConnected;
        if (!connected) {
            pressed.fill(false);
            justPressed.fill(false);
            justReleased.fill(false);
        }
    }

    void Controller::setPressed(ControllerButton button, bool isPressed) {
        if (!connected)
            return;
        const auto buttonIndex = index(button);
        if (buttonIndex >= pressed.size())
            return;
        if (isPressed) {
            justPressed[buttonIndex] |= !pressed[buttonIndex];
            pressed[buttonIndex] = true;
        } else {
            justReleased[buttonIndex] |= pressed[buttonIndex];
            pressed[buttonIndex] = false;
        }
    }

    const Controller& Input::controller(std::size_t inputIndex) const {
        if (inputIndex >= controllers.size())
            throw std::out_of_range { "Controller index is out of range" };
        return controllers[inputIndex];
    }

    bool Input::isTouched(std::size_t touchIndex) const {
        return touchIndex < touches.size() && touches[touchIndex].active;
    }

    const Touch& Input::touch(std::size_t touchIndex) const {
        if (touchIndex >= touches.size())
            throw std::out_of_range { "Touch index is out of range" };
        return touches[touchIndex];
    }

    void Input::beginFrame() {
        keys.beginFrame();
        mouse.beginFrame();
        for (auto& touch : touches) {
            touch.delta = {};
            touch.justPressed = false;
            touch.justReleased = false;
            if (!touch.active)
                touch = {};
        }
        for (auto& controller : controllers)
            controller.beginFrame();
    }

    void Input::reset() {
        keys = {};
        mouse = {};
        touches = {};
        for (auto& controller : controllers) {
            const bool connected = controller.isConnected();
            controller = {};
            controller.setConnected(connected);
        }
    }

    void Input::setKeyPressed(Key key, bool pressed, bool repeated) {
        keys.setPressed(key, pressed, repeated);
    }

    void Input::moveMouse(int x, int y, int deltaX, int deltaY) {
        mouse.moveTo(x, y, deltaX, deltaY);
    }

    void Input::setMousePressed(MouseButton button, bool pressed) {
        mouse.setPressed(button, pressed);
    }

    void Input::scrollMouse(int x, int y) {
        mouse.scrollX += x;
        mouse.scrollY += y;
    }

    void Input::touchDown(int64_t id, int x, int y) {
        Touch* touch = findTouch(id);
        if (!touch)
            touch = findAvailableTouch();
        if (!touch)
            return;
        *touch = {};
        touch->id = id;
        touch->position = { x, y };
        touch->active = true;
        touch->justPressed = true;
    }

    void Input::touchMove(int64_t id, int x, int y, int deltaX, int deltaY) {
        Touch* touch = findTouch(id);
        if (!touch)
            return;
        touch->position = { x, y };
        touch->delta.x += deltaX;
        touch->delta.y += deltaY;
    }

    void Input::touchUp(int64_t id, int x, int y, int deltaX, int deltaY, bool canceled) {
        Touch* touch = findTouch(id);
        if (!touch)
            return;
        touch->position = { x, y };
        touch->delta.x += deltaX;
        touch->delta.y += deltaY;
        touch->active = false;
        touch->justReleased = true;
        touch->canceled = canceled;
    }

    void Input::setControllerConnected(std::size_t controllerIndex, bool connected) {
        if (controllerIndex < controllers.size())
            controllers[controllerIndex].setConnected(connected);
    }

    void Input::setControllerPressed(
        std::size_t controllerIndex,
        ControllerButton button,
        bool pressed
    ) {
        if (controllerIndex < controllers.size())
            controllers[controllerIndex].setPressed(button, pressed);
    }

    Touch* Input::findTouch(int64_t id) {
        for (auto& touch : touches) {
            if (touch.active && touch.id == id)
                return &touch;
        }
        return nullptr;
    }

    Touch* Input::findAvailableTouch() {
        const auto available = std::find_if(touches.begin(), touches.end(), [](const Touch& touch) {
            return !touch.active && !touch.justReleased;
        });
        return available == touches.end() ? nullptr : &*available;
    }

}
