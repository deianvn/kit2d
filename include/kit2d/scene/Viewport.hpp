#ifndef KIT2D_SCENE_VIEWPORT_HPP
#define KIT2D_SCENE_VIEWPORT_HPP

#include "../core/Rect.hpp"
#include "OrthographicCamera.hpp"

namespace kit2d {

    class Viewport {
    public:
        enum Policy { Fit, Fill, Stretch };

        Viewport(
            float worldWidth,
            float worldHeight,
            Policy policy = Fit
        );
        void update(int screenWidth, int screenHeight);
        OrthographicCamera& getCamera();
        const OrthographicCamera& getCamera() const;
        const Rect& getScreenBounds() const;
        Projection getProjection() const;
        Vec2 project(const Vec2& world) const;
        Vec2 unproject(const Vec2& screen) const;

    private:
        float worldWidth;
        float worldHeight;
        Policy policy;
        OrthographicCamera camera;
        Rect screenBounds {};
    };

}

#endif
