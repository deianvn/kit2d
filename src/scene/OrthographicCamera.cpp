#include "../../include/kit2d/scene/OrthographicCamera.hpp"
#include "../../include/kit2d/core/Err.hpp"
#include "../core/Context.hpp"

#include <cmath>
#include <stdexcept>

namespace kit2d {

    OrthographicCamera::OrthographicCamera(float viewportWidth, float viewportHeight)
        : viewportWidth(viewportWidth), viewportHeight(viewportHeight) {

        validateConfiguration();
    }

    void OrthographicCamera::setViewport(float viewportWidth, float viewportHeight) {
        if (!std::isfinite(viewportWidth) || !std::isfinite(viewportHeight) ||
            viewportWidth <= 0.0f || viewportHeight <= 0.0f) {
            throw std::invalid_argument { "Camera viewport dimensions must be finite and positive" };
        }
        this->viewportWidth = viewportWidth;
        this->viewportHeight = viewportHeight;
        updated = false;
    }

    void OrthographicCamera::translate(float x, float y) {
        if (!std::isfinite(x) || !std::isfinite(y)) {
            throw std::invalid_argument { "Camera translation must be finite" };
        }
        position.x += x;
        position.y += y;
        updated = false;
    }

    void OrthographicCamera::rotate(float degrees) {
        if (!std::isfinite(degrees)) {
            throw std::invalid_argument { "Camera rotation must be finite" };
        }
        rotation += degrees;
        updated = false;
    }

    void OrthographicCamera::update() {
        if (!Context::handle) {
            throw std::logic_error { "Camera update requires an active graphics context" };
        }
        int screenWidth = 0;
        int screenHeight = 0;
        if (SDL_GetRendererOutputSize(Context::handle, &screenWidth, &screenHeight) != 0)
            throw Err {};
        update(screenWidth, screenHeight);
    }

    void OrthographicCamera::update(int screenWidth, int screenHeight) {
        validateConfiguration();
        if (screenWidth <= 0 || screenHeight <= 0) {
            throw std::invalid_argument { "Camera screen dimensions must be positive" };
        }

        const float radians = std::fmod(rotation, 360.0f) * 0.017453292519943295f;
        scaleX = static_cast<float>(screenWidth) / getVisibleWidth();
        scaleY = static_cast<float>(screenHeight) / getVisibleHeight();
        centerX = static_cast<float>(screenWidth) * 0.5f;
        centerY = static_cast<float>(screenHeight) * 0.5f;
        cosine = std::cos(radians);
        sine = std::sin(radians);
        updated = true;
    }

    Projection OrthographicCamera::getProjection() const {
        if (!updated) {
            throw std::logic_error { "Camera must be updated before creating a projection" };
        }
        const auto snapshot = *this;
        return [snapshot](const Vec2& world) {
            return snapshot.project(world);
        };
    }

    Vec2 OrthographicCamera::project(const Vec2& world) const {
        if (!updated) {
            throw std::logic_error { "Camera must be updated before projecting coordinates" };
        }
        if (!std::isfinite(world.x) || !std::isfinite(world.y)) {
            throw std::invalid_argument { "World coordinates must be finite" };
        }
        const float x = world.x - position.x;
        const float y = world.y - position.y;
        return Vec2 { centerX + (x * cosine - y * sine) * scaleX,
            centerY + (x * sine + y * cosine) * scaleY };
    }

    Vec2 OrthographicCamera::unproject(const Vec2& screen) const {
        if (!updated) {
            throw std::logic_error { "Camera must be updated before unprojecting coordinates" };
        }
        if (!std::isfinite(screen.x) || !std::isfinite(screen.y)) {
            throw std::invalid_argument { "Screen coordinates must be finite" };
        }
        const float x = (screen.x - centerX) / scaleX;
        const float y = (screen.y - centerY) / scaleY;
        return Vec2 { position.x + x * cosine + y * sine,
            position.y - x * sine + y * cosine };
    }

    float OrthographicCamera::getVisibleWidth() const {
        validateConfiguration();
        return viewportWidth * zoom;
    }

    float OrthographicCamera::getVisibleHeight() const {
        validateConfiguration();
        return viewportHeight * zoom;
    }

    bool OrthographicCamera::isUpdated() const {
        return updated;
    }

    void OrthographicCamera::validateConfiguration() const {
        if (!std::isfinite(position.x) || !std::isfinite(position.y) ||
            !std::isfinite(viewportWidth) || !std::isfinite(viewportHeight) ||
            !std::isfinite(zoom) || !std::isfinite(rotation) || viewportWidth <= 0.0f ||
            viewportHeight <= 0.0f || zoom <= 0.0f) {
            throw std::invalid_argument {
                "Camera position, viewport, zoom, and rotation must be finite; "
                "viewport and zoom must be positive"
            };
        }
    }

}
