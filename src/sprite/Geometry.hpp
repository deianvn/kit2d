#ifndef KIT2D_SPRITE_GEOMETRY_HPP
#define KIT2D_SPRITE_GEOMETRY_HPP

#include "kit2d/core/RenderTypes.hpp"
#include "kit2d/sprite/Vec2.hpp"
#include "../../include/kit2d/core/TextureView.hpp"

#include <array>
#include <cmath>
#include <initializer_list>
#include <stdexcept>
#include <utility>

namespace kit2d {
    namespace detail {

        inline void requireFinite(std::initializer_list<float> values) {
            for (float value : values) {
                if (!std::isfinite(value)) {
                    throw std::invalid_argument { "Sprite geometry must be finite" };
                }
            }
        }

        inline Color makeColor(
            float r,
            float g,
            float b,
            float a
        ) {
            requireFinite({ r, g, b, a });
            for (float value : { r, g, b, a }) {
                if (value < 0.0f || value > 1.0f) {
                    throw std::invalid_argument { "Color components must be between zero and one" };
                }
            }
            return Color { static_cast<std::uint8_t>(std::lround(r * 255.0f)),
                static_cast<std::uint8_t>(std::lround(g * 255.0f)),
                static_cast<std::uint8_t>(std::lround(b * 255.0f)),
                static_cast<std::uint8_t>(std::lround(a * 255.0f)) };
        }

        inline std::array<Vertex, 4> makeQuad(
            float x,
            float y,
            float originX,
            float originY,
            float width,
            float height,
            float scaleX,
            float scaleY,
            float rotation,
            float u,
            float v,
            float u2,
            float v2,
            Color color
        ) {

            requireFinite(
                { x, y, originX, originY, width, height, scaleX, scaleY, rotation, u, v, u2, v2 }
            );
            if (width < 0.0f || height < 0.0f) {
                throw std::invalid_argument { "Sprite dimensions must be non-negative" };
            }
            for (float value : { u, v, u2, v2 }) {
                if (value < 0.0f || value > 1.0f) {
                    throw std::invalid_argument {
                        "Texture coordinates must be between zero and one"
                    };
                }
            }

            const float radians = std::fmod(rotation, 360.0f) * 0.017453292519943295f;
            const float cosine = std::cos(radians);
            const float sine = std::sin(radians);
            float left = -originX * scaleX;
            float right = (width - originX) * scaleX;
            float top = -originY * scaleY;
            float bottom = (height - originY) * scaleY;
            // Keep the winding and shared triangle diagonal stable when a sprite is mirrored.
            if (scaleX < 0.0f) {
                std::swap(left, right);
                std::swap(u, u2);
            }
            if (scaleY < 0.0f) {
                std::swap(top, bottom);
                std::swap(v, v2);
            }
            const std::array<Vec2, 4> corners { { { left, top }, { right, top },
                { right, bottom }, { left, bottom } } };
            const std::array<Vec2, 4> coordinates { { { u, v }, { u2, v }, { u2, v2 },
                { u, v2 } } };
            std::array<Vertex, 4> vertices {};
            for (std::size_t i = 0; i < vertices.size(); ++i) {
                const float localX = corners[i].x;
                const float localY = corners[i].y;
                const float worldX = x + originX + localX * cosine - localY * sine;
                const float worldY = y + originY + localX * sine + localY * cosine;
                requireFinite({ worldX, worldY });
                vertices[i] = Vertex { worldX, worldY, color, coordinates[i].x, coordinates[i].y };
            }
            return vertices;
        }

        inline std::array<Vertex, 4> makeQuad(
            const TextureView& region,
            float x,
            float y,
            float originX,
            float originY,
            float width,
            float height,
            float scaleX,
            float scaleY,
            float rotation,
            Color color,
            bool flipX = false,
            bool flipY = false
        ) {

            const auto size = region.getTextureSize();
            const int textureWidth = size.x;
            const int textureHeight = size.y;
            const auto& rect = region.getTextureRect();
            if (textureWidth <= 0 || textureHeight <= 0 ||
                rect.x < 0 || rect.y < 0 || rect.width < 0 || rect.height < 0 ||
                rect.width > textureWidth || rect.height > textureHeight ||
                rect.x > textureWidth - rect.width || rect.y > textureHeight - rect.height) {
                throw std::invalid_argument { "Texture region must be inside its texture" };
            }
            const float u = static_cast<float>(rect.x) / textureWidth;
            const float v = static_cast<float>(rect.y) / textureHeight;
            const float u2 = static_cast<float>(rect.x + rect.width) / textureWidth;
            const float v2 = static_cast<float>(rect.y + rect.height) / textureHeight;
            return makeQuad(
                x, y, originX, originY, width, height, scaleX, scaleY, rotation, flipX ? u2 : u,
                flipY ? v2 : v, flipX ? u : u2, flipY ? v : v2, color
            );
        }

    }
}

#endif
