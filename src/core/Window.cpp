#include "kit2d/core/Window.hpp"
#include "kit2d/platform/Backend.hpp"
#include "Context.hpp"

#include <utility>

namespace kit2d {

    Window::Window(
        const char* title,
        int x,
        int y,
        int width,
        int height,
        uint32_t flags
    ) {
        platform::InputWriter writer { input };
        display = platform::openDisplay(title, { x, y, width, height }, flags, writer);
        Context::handle = &display->getRenderer();
    }

    Window::~Window() {
        if (Context::handle == &display->getRenderer())
            Context::handle = nullptr;
    }

    void Window::onRender(OnRenderCallback onRenderCallback) {
        this->onRenderCallback = std::move(onRenderCallback);
    }

    void Window::onUpdate(OnUpdateCallback onUpdateCallback) {
        this->onUpdateCallback = std::move(onUpdateCallback);
    }

    Input& Window::getInput() {
        return input;
    }

    const Input& Window::getInput() const {
        return input;
    }

    Rect Window::getBounds() const {
        return display->getBounds();
    }

    void Window::close() {
        running = false;
    }

    void Window::loop() {
        Context::handle = &display->getRenderer();
        Graphics graphics;
        platform::InputWriter writer { input };
        running = true;
        auto lastTime = platform::timeSeconds();

        while (running) {
            input.beginFrame();
            running = display->pollInput(writer);
            const auto currentTime = platform::timeSeconds();
            if (onUpdateCallback)
                onUpdateCallback(static_cast<float>(currentTime - lastTime));
            lastTime = currentTime;
            if (running && onRenderCallback)
                onRenderCallback(graphics);
        }
    }

}
