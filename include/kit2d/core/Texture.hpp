#ifndef KIT2D_CORE_TEXTURE_HPP
#define KIT2D_CORE_TEXTURE_HPP

#include <cstdint>
#include <cstddef>
#include <memory>

#include "Point.hpp"
#include "Rect.hpp"
#include "RenderTypes.hpp"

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
        explicit operator bool() const noexcept { return static_cast<bool>(resource); }
        static Texture fromRgba(int width, int height, const std::uint8_t* pixels, std::size_t pitch);
        static Texture streaming(int width, int height, TextureFilter filter = TextureFilter::Linear,
                                 BlendMode blend = BlendMode::Opaque);
        void updateRgba(const std::uint8_t* pixels, std::size_t pitch);
        void updateRgbaRegion(const Rect& rect, const std::uint8_t* pixels, std::size_t pitch);
        void setFilter(TextureFilter filter);

    private:
        friend class TextureView;
        std::shared_ptr<platform::TextureResource> resource;
    };

}

#endif
