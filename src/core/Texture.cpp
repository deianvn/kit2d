#include "kit2d/core/Texture.hpp"
#include "kit2d/platform/Backend.hpp"
#include "Context.hpp"

namespace kit2d {

    Texture::Texture() = default;

    Texture::Texture(Texture&& texture) noexcept = default;

    Texture& Texture::operator=(Texture&& other) noexcept = default;

    Texture::~Texture() = default;

    void Texture::loadFromFile(const char* path) {
        resource = Context::renderer().loadTexture(path);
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
        return texture;
    }

}
