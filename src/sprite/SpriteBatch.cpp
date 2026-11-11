#include "../../include/kit2d/sprite/SpriteBatch.hpp"
#include "../../include/kit2d/core/Renderer.hpp"

#include <algorithm>
#include <stdexcept>

namespace kit2d {

    SpriteBatch::SpriteBatch(std::size_t size) : capacity(size) {
        if (size < 1 || size > 8191) {
            throw std::invalid_argument { "Sprite batch capacity must be between 1 and 8191" };
        }
        vertices.reserve(size * 4);
        indices.reserve(size * 6);
        for (std::size_t i = 0; i < size; ++i) {
            const int base = static_cast<int>(i * 4);
            for (int index : { 0, 1, 2, 2, 3, 0 }) {
                indices.push_back(base + index);
            }
        }
    }

    void SpriteBatch::begin() {
        begin(defaultRenderer);
    }

    void SpriteBatch::begin(Renderer& renderer) {
        if (isDrawing())
            throw std::logic_error { "Sprite batch has already begun" };
        this->renderer = &renderer;
        renderCalls = 0;
        lastTexture = nullptr;
    }

    void SpriteBatch::clearCamera() {
        if (isDrawing())
            flush();
        cameraProjection = {};
    }

    bool SpriteBatch::hasCamera() const {
        return static_cast<bool>(cameraProjection);
    }

    void SpriteBatch::end() {
        requireDrawing();
        flush();
        renderer = nullptr;
        lastTexture = nullptr;
    }

    void SpriteBatch::flush() {
        requireDrawing();
        if (vertices.empty())
            return;
        const auto spriteCount = vertices.size() / 4;
        renderer->drawGeometry(
            lastTexture, vertices.data(), static_cast<int>(vertices.size()), indices.data(),
            static_cast<int>(spriteCount * 6),
            blendingEnabled ? SDL_BLENDMODE_BLEND : SDL_BLENDMODE_NONE
        );
        ++renderCalls;
        maxSpritesInBatch = std::max(maxSpritesInBatch, static_cast<int>(spriteCount));
        vertices.clear();
    }

    bool SpriteBatch::isDrawing() const {
        return renderer != nullptr;
    }

    void SpriteBatch::requireDrawing() const {
        if (!isDrawing())
            throw std::logic_error { "Sprite batch drawing requires begin/end" };
    }

    void SpriteBatch::enableBlending() {
        if (blendingEnabled)
            return;
        if (isDrawing())
            flush();
        blendingEnabled = true;
    }

    void SpriteBatch::disableBlending() {
        if (!blendingEnabled)
            return;
        if (isDrawing())
            flush();
        blendingEnabled = false;
    }

    bool SpriteBatch::isBlendingEnabled() const {
        return blendingEnabled;
    }

    void SpriteBatch::append(
        SDL_Texture* texture,
        const SDL_Vertex* source,
        std::size_t count
    ) {
        for (std::size_t offset = 0; offset < count; offset += 4) {
            if (texture != lastTexture || vertices.size() == capacity * 4)
                flush();
            lastTexture = texture;
            if (cameraProjection) {
                for (std::size_t i = 0; i < 4; ++i) {
                    SDL_Vertex vertex = source[offset + i];
                    vertex.position = cameraProjection(vertex.position);
                    vertices.push_back(vertex);
                }
            } else {
                vertices.insert(vertices.end(), source + offset, source + offset + 4);
            }
        }
    }

    void SpriteBatch::draw(Sprite& sprite) {
        requireDrawing();
        if (sprite.textureViews.empty() || !sprite.textureViews[sprite.frameIndex].sdlTexture)
            return;
        sprite.updateVertices();
        append(
            sprite.textureViews[sprite.frameIndex].sdlTexture, sprite.vertices.data(),
            sprite.vertices.size()
        );
    }

}
