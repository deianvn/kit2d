#ifndef KIT2D_SPRITE_SPRITE_BATCH_HPP
#define KIT2D_SPRITE_SPRITE_BATCH_HPP

#include <cstddef>
#include <vector>

#include "Projection.hpp"
#include "Sprite.hpp"
#include "../core/Graphics.hpp"

namespace kit2d {

    class SpriteBatch {
    public:
        explicit SpriteBatch(std::size_t size = 1000);
        SpriteBatch(const SpriteBatch&) = delete;
        SpriteBatch& operator=(const SpriteBatch&) = delete;
        void begin();
        void begin(Graphics& graphics);
        void setProjection(Projection projection);
        void clearProjection();
        bool hasProjection() const;
        void end();
        void abort() noexcept;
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
            const TextureView& texture,
            const Vertex* vertices,
            std::size_t count
        );

        std::size_t capacity;
        Graphics defaultGraphics;
        Graphics* graphics { nullptr };
        Projection projection;
        TextureView lastTexture;
        std::vector<Vertex> vertices;
        std::vector<int> indices;
        bool blendingEnabled { true };
    };

}

#endif
