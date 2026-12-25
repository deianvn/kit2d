#include "kit2d/core/Texture.hpp"
#include "kit2d/platform/Backend.hpp"
#include "Context.hpp"

#include <stdexcept>
#include <limits>

namespace kit2d {

    Texture::Texture() = default;

    Texture::Texture(Texture&& texture) noexcept = default;

    Texture& Texture::operator=(Texture&& other) noexcept = default;

    Texture::~Texture() = default;

    void Texture::loadFromFile(const char* path) {
        if (!path || !*path)
            throw std::invalid_argument { "A texture path is required" };
        auto loaded = Context::renderer().loadTexture(path);
        if (!loaded)
            throw std::runtime_error { std::string("Empty texture returned for ") + path };
        resource = std::move(loaded);
    }

    const Point& Texture::getSize() const {
        static const Point empty;
        return resource ? resource->size : empty;
    }

    const platform::TextureResource* Texture::getResource() const {
        return resource.get();
    }

    Texture Texture::createSolid(
        int width,
        int height,
        uint8_t r,
        uint8_t g,
        uint8_t b,
        uint8_t a
    ) {
        Texture texture;
        texture.resource = Context::renderer().createSolidTexture({ width, height }, { r, g, b, a });
        if (!texture.resource)
            throw std::runtime_error { "Backend returned an empty solid texture" };
        return texture;
    }

    static void checkRgba(int width, int height, const std::uint8_t* pixels, std::size_t pitch) {
        if (width <= 0 || height <= 0 || !pixels || pitch > std::numeric_limits<int>::max() ||
            pitch / 4 < static_cast<std::size_t>(width))
            throw std::invalid_argument("Invalid RGBA texture");
    }

    Texture Texture::fromRgba(int width, int height, const std::uint8_t* pixels, std::size_t pitch) {
        checkRgba(width, height, pixels, pitch);
        Texture texture;
        texture.resource = Context::renderer().createRgbaTexture({width, height}, pixels, pitch);
        if (!texture.resource) throw std::runtime_error("Backend does not support RGBA image uploads");
        return texture;
    }

    Texture Texture::streaming(int width, int height, TextureFilter filter, BlendMode blend) {
        if (width <= 0 || height <= 0)
            throw std::invalid_argument("Invalid streaming texture dimensions");
        Texture texture;
        texture.resource = Context::renderer().createStreamingTexture({width, height}, filter, blend);
        if (!texture.resource) throw std::runtime_error("Backend returned an empty streaming texture");
        return texture;
    }

    void Texture::updateRgba(const std::uint8_t* pixels, std::size_t pitch) {
        checkRgba(getSize().x, getSize().y, pixels, pitch);
        Context::renderer().updateRgba(*resource, pixels, pitch);
    }

    void Texture::updateRgbaRegion(const Rect& rect, const std::uint8_t* pixels, std::size_t pitch) {
        if (!resource) throw std::logic_error("Cannot update an empty texture");
        const auto size = getSize();
        if (rect.x < 0 || rect.y < 0 || rect.width <= 0 || rect.height <= 0 ||
            rect.x + rect.width > size.x || rect.y + rect.height > size.y) {
            throw std::invalid_argument("Texture update region is out of bounds");
        }
        checkRgba(rect.width, rect.height, pixels, pitch);
        Context::renderer().updateRgbaRegion(*resource, rect, pixels, pitch);
    }

    void Texture::setFilter(TextureFilter filter) {
        if (!resource) throw std::logic_error("Cannot filter an empty texture");
        Context::renderer().setTextureFilter(*resource, filter);
    }

}
