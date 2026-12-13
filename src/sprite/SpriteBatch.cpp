#include "../../include/kit2d/sprite/SpriteBatch.hpp"
#include "../../include/kit2d/core/Graphics.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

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
        begin(defaultGraphics);
    }

    void SpriteBatch::begin(Graphics& graphics) {
        if (isDrawing())
            throw std::logic_error { "Sprite batch has already begun" };
        this->graphics = &graphics;
        renderCalls = 0;
        lastTexture = {};
    }

    void SpriteBatch::setProjection(Projection projection) {
        if (!projection)
            throw std::invalid_argument { "Projection must be callable" };
        if (isDrawing())
            flush();
        this->projection = std::move(projection);
    }

    void SpriteBatch::clearProjection() {
        if (isDrawing())
            flush();
        projection = {};
    }

    bool SpriteBatch::hasProjection() const {
        return static_cast<bool>(projection);
    }

    void SpriteBatch::end() {
        requireDrawing();
        try {
            flush();
        } catch (...) {
            abort();
            throw;
        }
        abort();
    }

    void SpriteBatch::abort() noexcept {
        vertices.clear();
        graphics = nullptr;
        lastTexture = {};
    }

    void SpriteBatch::flush() {
        requireDrawing();
        if (vertices.empty())
            return;
        const auto spriteCount = vertices.size() / 4;
        graphics->drawGeometry(
            lastTexture, vertices.data(), static_cast<int>(vertices.size()), indices.data(),
            static_cast<int>(spriteCount * 6),
            blendingEnabled ? BlendMode::Alpha : BlendMode::Opaque
        );
        ++renderCalls;
        maxSpritesInBatch = std::max(maxSpritesInBatch, static_cast<int>(spriteCount));
        vertices.clear();
    }

    bool SpriteBatch::isDrawing() const {
        return graphics != nullptr;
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
        const TextureView& texture,
        const Vertex* source,
        std::size_t count
    ) {
        for (std::size_t offset = 0; offset < count; offset += 4) {
            if (texture.resource != lastTexture.resource || vertices.size() == capacity * 4)
                flush();
            if (texture.resource != lastTexture.resource)
                lastTexture = texture;
            if (projection) {
                std::array<Vertex, 4> quad;
                for (std::size_t i = 0; i < 4; ++i) {
                    Vertex vertex = source[offset + i];
                    const Vec2 projected = projection({ vertex.x, vertex.y });
                    vertex.x = projected.x;
                    vertex.y = projected.y;
                    quad[i] = vertex;
                }
                vertices.insert(vertices.end(), quad.begin(), quad.end());
            } else {
                vertices.insert(vertices.end(), source + offset, source + offset + 4);
            }
        }
    }

    void SpriteBatch::draw(Sprite& sprite) {
        requireDrawing();
        if (sprite.textureViews.empty() || !sprite.textureViews[sprite.frameIndex].hasTexture())
            return;
        sprite.updateVertices();
        append(
            sprite.textureViews[sprite.frameIndex], sprite.vertices.data(),
            sprite.vertices.size()
        );
    }

}
