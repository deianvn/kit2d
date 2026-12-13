#include "../../include/kit2d/scene/Viewport.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace kit2d {

    Viewport::Viewport(
        float worldWidth,
        float worldHeight,
        Policy policy
    )
        : worldWidth(worldWidth), worldHeight(worldHeight), policy(policy),
          camera(worldWidth, worldHeight) {

        camera.position = { worldWidth * 0.5f, worldHeight * 0.5f };
    }

    void Viewport::update(int screenWidth, int screenHeight) {
        if (screenWidth <= 0 || screenHeight <= 0)
            throw std::invalid_argument { "Viewport screen dimensions must be positive" };
        int width = screenWidth;
        int height = screenHeight;
        if (policy != Stretch) {
            const float scaleX = screenWidth / worldWidth;
            const float scaleY = screenHeight / worldHeight;
            const float scale = policy == Fit ? std::min(scaleX, scaleY) :
                std::max(scaleX, scaleY);
            width = std::max(1, static_cast<int>(std::round(worldWidth * scale)));
            height = std::max(1, static_cast<int>(std::round(worldHeight * scale)));
        }
        screenBounds = { (screenWidth - width) / 2, (screenHeight - height) / 2, width, height };
        camera.setViewport(worldWidth, worldHeight);
        camera.update(width, height);
    }

    OrthographicCamera& Viewport::getCamera() {
        return camera;
    }

    const OrthographicCamera& Viewport::getCamera() const {
        return camera;
    }

    const Rect& Viewport::getScreenBounds() const {
        return screenBounds;
    }

    Projection Viewport::getProjection() const {
        const auto projection = camera.getProjection();
        const Vec2 offset { static_cast<float>(screenBounds.x),
            static_cast<float>(screenBounds.y) };
        return [projection, offset](const Vec2& world) {
            return projection(world) + offset;
        };
    }

    Vec2 Viewport::project(const Vec2& world) const {
        const auto point = camera.project(world);
        return { point.x + screenBounds.x, point.y + screenBounds.y };
    }

    Vec2 Viewport::unproject(const Vec2& screen) const {
        return camera.unproject({ screen.x - screenBounds.x, screen.y - screenBounds.y });
    }

}
