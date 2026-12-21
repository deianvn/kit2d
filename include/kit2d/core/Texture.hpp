#ifndef KIT2D_CORE_TEXTURE_HPP
#define KIT2D_CORE_TEXTURE_HPP

#include <cstdint>
#include <cstddef>
#include <memory>

#include "Point.hpp"

namespace kit2d {

    namespace platform {
        class TextureResource;
    }

    class Texture {
    public:
        Texture();
        Texture(const Texture&) = delete;
        Texture& operator=(const Texture&) = delete;
        Texture(Texture&& texture) noexcept;
        Texture& operator=(Texture&& other) noexcept;
        ~Texture();
        void loadFromFile(const char* path);
        const Point& getSize() const;

        // Creates a solid-colour render-target texture (requires an active graphics context)
        static Texture createSolid(
            int width,
            int height,
            uint8_t r,
            uint8_t g,
            uint8_t b,
            uint8_t a = 255
        );

        const platform::TextureResource* getResource() const;
        static Texture fromRgba(int width, int height, const std::uint8_t* pixels, std::size_t pitch);

    private:
        friend class TextureView;
        std::shared_ptr<platform::TextureResource> resource;
    };

}

#endif
