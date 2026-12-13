#include "kit2d/core/Window.hpp"
#include "kit2d/platform/Backend.hpp"
#include "Context.hpp"

#include <cmath>
#include <stdexcept>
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

    void Window::setFrameRateLimit(int framesPerSecond) {
        if (framesPerSecond < 0)
            throw std::invalid_argument { "Frame rate limit must be non-negative" };
        frameRateLimit = framesPerSecond;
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

        double deadline = lastTime;
        bool suspended = false;
        while (running) {
            input.beginFrame();
            running = display->pollInput(writer);
            const auto currentTime = platform::timeSeconds();
            const auto activity = display->takeActivity();
            if (activity == platform::DisplayActivity::Suspended) {
                suspended = true;
                if (running)
                    platform::delay(50);
                continue;
            }
            if (suspended || activity == platform::DisplayActivity::Resumed) {
                lastTime = deadline = currentTime;
                suspended = false;
            }
            if (onUpdateCallback)
                onUpdateCallback(static_cast<float>(currentTime - lastTime));
            lastTime = currentTime;
            if (running && onRenderCallback)
                onRenderCallback(graphics);
            if (running && frameRateLimit > 0) {
                deadline += 1.0 / frameRateLimit;
                const double now = platform::timeSeconds();
                if (deadline > now)
                    platform::delay(static_cast<int>(std::ceil((deadline - now) * 1000.0)));
                else
                    deadline = now;
            } else {
                deadline = currentTime;
            }
        }
    }

}
