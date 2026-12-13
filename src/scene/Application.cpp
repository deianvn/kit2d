#include "../../include/kit2d/scene/Application.hpp"
#include "../../include/kit2d/scene/Stage.hpp"

#include <algorithm>
#include <cmath>
#include <exception>
#include <utility>

namespace kit2d {

    Application::Application(Window& window) : window(window) {
        window.bind(this, [this](float delta) { update(delta); },
            [this](Graphics& graphics) { render(graphics); });
    }

    Application::~Application() {
        window.unbind(this);
    }

    struct Application::DispatchScope {
        Application& app;
        int exceptions = std::uncaught_exceptions();
        explicit DispatchScope(Application& app) : app(app) { app.dispatching = true; }
        ~DispatchScope() {
            if (std::uncaught_exceptions() > exceptions) {
                app.transitionRequested = false;
                app.pendingStage.reset();
            }
            app.dispatching = false;
        }
    };

    void Application::update(float deltaTime) {
        commitStage();
        if (stage) {
            DispatchScope scope { *this };
            stage->updateViewport();
            stage->update(deltaTime);
        }
        commitStage();
    }

    void Application::render(Graphics& graphics) {
        DispatchScope scope { *this };
        if (!this->stage)
            return;
        const auto bounds = this->window.getBounds();
        if (bounds.width <= 0 || bounds.height <= 0)
            return;
        this->stage->updateViewport();
        const auto output = graphics.getOutputSize();
        if (output.x <= 0 || output.y <= 0)
            return;
        const float scaleX = static_cast<float>(output.x) / bounds.width;
        const float scaleY = static_cast<float>(output.y) / bounds.height;
        const auto& viewport = this->stage->getViewport();
        const auto projection = viewport.getProjection();
        const auto screen = viewport.getScreenBounds();
        const int left = std::max(0, static_cast<int>(std::round(screen.x * scaleX)));
        const int top = std::max(0, static_cast<int>(std::round(screen.y * scaleY)));
        const int right = std::min(output.x,
            static_cast<int>(std::round((screen.x + screen.width) * scaleX)));
        const int bottom = std::min(output.y,
            static_cast<int>(std::round((screen.y + screen.height) * scaleY)));
        const Rect clip { left, top, right - left, bottom - top };
        graphics.setClipRect();
        graphics.setColor(0, 0, 0, 255);
        graphics.clear();
        graphics.setClipRect(&clip);
        try {
            spriteBatch.setProjection([projection, scaleX, scaleY](const Vec2& world) {
                const auto screen = projection(world);
                return Vec2 { screen.x * scaleX, screen.y * scaleY };
            });
            spriteBatch.begin(graphics);
            this->stage->render(spriteBatch);
            spriteBatch.end();
        } catch (...) {
            spriteBatch.abort();
            try { graphics.setClipRect(); } catch (...) { /* Preserve the render error. */ }
            throw;
        }
        graphics.setClipRect();
        graphics.present();
    }

    void Application::setStage(std::unique_ptr<Stage> candidate) {
        pendingStage = std::move(candidate);
        transitionRequested = true;
        if (!dispatching)
            commitStage();
    }

    void Application::commitStage() {
        if (!transitionRequested)
            return;
        DispatchScope scope { *this };
        auto candidate = std::move(pendingStage);
        transitionRequested = false;
        if (candidate) {
            candidate->setApplication(*this);
            candidate->prepare();
        }
        stage = std::move(candidate);
    }

    void Application::play() {
        window.loop();
    }

    void Application::close() {
        window.close();
    }

    Input& Application::getInput() {
        return window.getInput();
    }

    const Input& Application::getInput() const {
        return window.getInput();
    }

    Rect Application::bounds() {
        return window.getBounds();
    }

}
