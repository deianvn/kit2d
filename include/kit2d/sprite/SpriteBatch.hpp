#ifndef KIT2D_SPRITE_SPRITE_BATCH_HPP
#define KIT2D_SPRITE_SPRITE_BATCH_HPP

#include <cstddef>
#include <functional>
#include <stdexcept>
#include <vector>

#include "Sprite.hpp"
#include "../core/Renderer.hpp"

namespace kit2d {

    class SpriteBatch {
    public:
        explicit SpriteBatch(std::size_t size = 1000);
        SpriteBatch(const SpriteBatch&) = delete;
        SpriteBatch& operator=(const SpriteBatch&) = delete;
        void begin();
        void begin(Renderer& renderer);
        template <typename Camera>
        void setCamera(const Camera& camera) {
            if (!camera.isUpdated()) {
                throw std::logic_error {
                    "Camera must be updated before attaching it to a sprite batch"
                };
            }
            if (isDrawing())
                flush();
            cameraProjection = [camera](const SDL_FPoint& point) {
                const auto projected = camera.project({ point.x, point.y });
                return SDL_FPoint { projected.x, projected.y };
            };
        }
        void clearCamera();
        bool hasCamera() const;
        void end();
        void flush();
        bool isDrawing() const;
        void enableBlending();
        void disableBlending();
        bool isBlendingEnabled() const;
        void draw(Sprite& sprite);

        int renderCalls { 0 };
        int maxSpritesInBatch { 0 };

    private:
        void requireDrawing() const;
        void append(
            SDL_Texture* texture,
            const SDL_Vertex* vertices,
            std::size_t count
        );

        std::size_t capacity;
        Renderer defaultRenderer;
        Renderer* renderer { nullptr };
        std::function<SDL_FPoint(const SDL_FPoint&)> cameraProjection;
        SDL_Texture* lastTexture { nullptr };
        std::vector<SDL_Vertex> vertices;
        std::vector<int> indices;
        bool blendingEnabled { true };
    };

}

#endif
