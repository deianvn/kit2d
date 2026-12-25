#include "kit2d/core/Window.hpp"
#include "kit2d/core/Flags.hpp"
#include "kit2d/platform/Backend.hpp"
#include "Context.hpp"

#include <atomic>
#include <cmath>
#include <stdexcept>
#include <utility>

namespace kit2d {
    namespace {
        std::atomic<bool> windowOpen { false };
    }

    Window::Window(const WindowConfig& config)
        : Window(config.windowTitle.c_str(), Flags::WINDOWPOS_CENTERED, Flags::WINDOWPOS_CENTERED,
                 config.width, config.height, Flags::WINDOW_UI | Flags::WINDOW_ALLOW_HIGHDPI |
                 (config.transparent ? Flags::WINDOW_TRANSPARENT : 0u) |
                 (config.hidden ? Flags::WINDOW_HIDDEN : config.fullscreen
                    ? Flags::WINDOW_FULLSCREEN_DESKTOP : Flags::WINDOW_RESIZABLE)) {}

    Window::Window(
        const char* title,
        int x,
        int y,
        int width,
        int height,
        uint32_t flags
    ) {
        if (windowOpen.exchange(true))
            throw std::logic_error { "Kit2D supports one live window" };
        platform::InputWriter writer { input };
        try {
            display = platform::openDisplay(title, { x, y, width, height }, flags, writer);
            if (!display)
                throw std::runtime_error { "Backend returned an empty display" };
            Context::handle = &display->getRenderer();
        } catch (...) {
            windowOpen.store(false);
            throw;
        }
    }

    Window::~Window() {
        if (Context::handle == &display->getRenderer())
            Context::handle = nullptr;
        display.reset();
        windowOpen.store(false);
    }

    void Window::onRender(OnRenderCallback onRenderCallback) {
        renderOwner = nullptr;
        this->onRenderCallback = std::move(onRenderCallback);
    }

    void Window::onUpdate(OnUpdateCallback onUpdateCallback) {
        updateOwner = nullptr;
        this->onUpdateCallback = std::move(onUpdateCallback);
    }

    void Window::bind(const Application* owner, OnUpdateCallback update, OnRenderCallback render) {
        onUpdateCallback = std::move(update);
        onRenderCallback = std::move(render);
        updateOwner = renderOwner = owner;
    }

    void Window::unbind(const Application* owner) noexcept {
        if (updateOwner == owner)
            onUpdate({});
        if (renderOwner == owner)
            onRender({});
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

    void Window::setFullscreen(bool enabled) {
        display->setFullscreen(enabled);
    }

    std::vector<ControllerInfo> Window::controllers() const {
        return display->controllers();
    }

    EventFrame Window::pollEvents(MouseMode mouse) {
        if (Context::handle != &display->getRenderer() || inLoop)
            throw std::logic_error("Poll events outside Window::loop on the window thread");
        input.beginFrame();
        EventFrame frame;
        platform::InputWriter writer(input, &frame, mouse);
        frame.quitRequested = !display->pollInput(writer);
        return frame;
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
        if (Context::handle != &display->getRenderer() || inLoop)
            throw std::logic_error { "Enter the window loop once, on its creating thread" };
        struct LoopScope {
            bool& flag;
            explicit LoopScope(bool& flag) : flag(flag) { flag = true; }
            ~LoopScope() { flag = false; }
        } scope { inLoop };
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
