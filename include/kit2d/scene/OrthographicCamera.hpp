#ifndef KIT2D_SCENE_ORTHOGRAPHIC_CAMERA_HPP
#define KIT2D_SCENE_ORTHOGRAPHIC_CAMERA_HPP

#include "../sprite/Projection.hpp"

namespace kit2d {

    class OrthographicCamera {
    public:
        OrthographicCamera(float viewportWidth, float viewportHeight);

        void setViewport(float viewportWidth, float viewportHeight);
        void translate(float x, float y);
        void rotate(float degrees);
        void update();
        void update(int screenWidth, int screenHeight);
        Projection getProjection() const;
        Vec2 project(const Vec2& world) const;
        Vec2 unproject(const Vec2& screen) const;
        float getVisibleWidth() const;
        float getVisibleHeight() const;
        bool isUpdated() const;

        Vec2 position;
        float viewportWidth;
        float viewportHeight;
        float zoom { 1.0f };
        float rotation { 0.0f };

    private:
        void validateConfiguration() const;

        float scaleX { 1.0f };
        float scaleY { 1.0f };
        float centerX { 0.0f };
        float centerY { 0.0f };
        float cosine { 1.0f };
        float sine { 0.0f };
        bool updated { false };
    };

}

#endif
