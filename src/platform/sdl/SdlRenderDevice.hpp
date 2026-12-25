#ifndef KIT2D_PLATFORM_SDL_RENDER_DEVICE_HPP
#define KIT2D_PLATFORM_SDL_RENDER_DEVICE_HPP

#include "kit2d/platform/Backend.hpp"

#include <SDL3/SDL.h>

namespace kit2d::platform {

    class SdlRenderDevice final : public RenderDevice {
    public:
        // Owns the supplied renderer.
        explicit SdlRenderDevice(SDL_Renderer* renderer);

        std::unique_ptr<TextureResource> loadTexture(const char* path) override;
        std::unique_ptr<TextureResource> createSolidTexture(Point size, Color color) override;
        std::unique_ptr<TextureResource> createRgbaTexture(Point size, const std::uint8_t* pixels, std::size_t pitch) override;
        std::unique_ptr<TextureResource> createStreamingTexture(Point size, TextureFilter filter, BlendMode blend) override;
        void updateRgba(const TextureResource& texture, const std::uint8_t* pixels, std::size_t pitch) override;
        void updateRgbaRegion(const TextureResource& texture, const Rect& rect, const std::uint8_t* pixels, std::size_t pitch) override;
        void setTextureFilter(const TextureResource& texture, TextureFilter filter) override;
        void setLogicalSize(Point size) override;
        Point getPhysicalOutputSize() const override;
        Point getLogicalSize() const override;
        void setTarget(const TextureResource* texture) override;
        void setClipRect(const Rect* rect) override;
        void setColor(Color color) override;
        Point getOutputSize() const override;
        void clear() override;
        void drawTexture(
            const TextureResource& texture,
            const Rect& source,
            const Rect& destination
        ) override;
        void drawGeometry(
            const TextureResource& texture,
            const Vertex* vertices,
            int vertexCount,
            const int* indices,
            int indexCount,
            BlendMode blendMode
        ) override;
        void drawPoint(int x, int y) override;
        void drawLine(
            int x1,
            int y1,
            int x2,
            int y2
        ) override;
        void drawRect(const Rect& rect) override;
        void fillRect(const Rect& rect) override;
        void present() override;

        SDL_Renderer* nativeRenderer() const;
        SDL_Texture* nativeTexture(const TextureResource& texture) const;

    private:
        std::shared_ptr<SDL_Renderer> renderer;
        std::vector<SDL_Vertex> nativeVertices;
    };

}

#endif
