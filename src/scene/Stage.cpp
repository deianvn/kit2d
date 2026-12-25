#include "../../include/kit2d/scene/Stage.hpp"
#include "../../include/kit2d/scene/Application.hpp"

#include <utility>
#include <stdexcept>

namespace kit2d {

    Stage::Stage() : Stage(Viewport { 1.0f, 1.0f, Viewport::Stretch }) {
    }

    Stage::Stage(Viewport viewport)
        : application(nullptr), viewport(std::move(viewport)) {
    }

    Stage::Stage(Application& application)
        : Stage(application, Viewport { static_cast<float>(application.bounds().width),
              static_cast<float>(application.bounds().height), Viewport::Stretch }) {
    }

    Stage::Stage(Application& application, Viewport viewport)
        : application(&application), viewport(std::move(viewport)) {
        updateViewport();
    }

    Stage::~Stage() {
    }

    void Stage::setApplication(Application& application) {
        this->application = &application;
        updateViewport();
    }

    Application& Stage::getApplication() {
        if (!application)
            throw std::logic_error { "Stage has no attached application" };
        return *application;
    }

    const Application& Stage::getApplication() const {
        if (!application)
            throw std::logic_error { "Stage has no attached application" };
        return *application;
    }

    Input& Stage::getInput() {
        return getApplication().getInput();
    }

    const Input& Stage::getInput() const {
        return getApplication().getInput();
    }

    void Stage::updateViewport() {
        if (!application)
            return;
        const auto bounds = application->bounds();
        if (bounds.width > 0 && bounds.height > 0)
            viewport.update(bounds.width, bounds.height);
    }

    void Stage::setViewport(Viewport viewport) {
        this->viewport = std::move(viewport);
        updateViewport();
    }

    Viewport& Stage::getViewport() {
        return viewport;
    }

    const Viewport& Stage::getViewport() const {
        return viewport;
    }

    void Stage::prepare() {
    }

    void Stage::update([[maybe_unused]] float deltaTime) {
    }

    void Stage::render([[maybe_unused]] SpriteBatch& spriteBatch) {
    }

}
