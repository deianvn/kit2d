#include "SdlRenderDevice.hpp"
#include "kit2d/core/Err.hpp"

#if KIT2D_USE_SDL_IMAGE
#include <SDL3_image/SDL_image.h>
#endif

#include <string>
#include <utility>

namespace kit2d::platform {
    namespace {

        using NativeTexture = std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)>;

        class SdlTexture final : public TextureResource {
        public:
            SdlTexture(
                Point size,
                NativeTexture texture,
                const std::shared_ptr<SDL_Renderer>& renderer
            )
                : TextureResource(size), texture(std::move(texture)), renderer(renderer) {
            }

            ~SdlTexture() override {
                // SDL destroys all remaining native textures when its renderer closes.
                if (renderer.expired())
                    texture.release();
            }

            NativeTexture texture;
            std::weak_ptr<SDL_Renderer> renderer;
        };

        void checkSdl(bool success) {
            if (!success)
                throw Err { SDL_GetError() };
        }

        SDL_FRect renderRect(const Rect& rect) {
            return { static_cast<float>(rect.x), static_cast<float>(rect.y),
                static_cast<float>(rect.width), static_cast<float>(rect.height) };
        }

    }

    SdlRenderDevice::SdlRenderDevice(SDL_Renderer* renderer) {
        if (!renderer)
            throw Err { SDL_GetError() };
        this->renderer.reset(renderer, SDL_DestroyRenderer);
    }

    SDL_Renderer* SdlRenderDevice::nativeRenderer() const {
        return renderer.get();
    }

    SDL_Texture* SdlRenderDevice::nativeTexture(const TextureResource& texture) const {
        const auto* native = dynamic_cast<const SdlTexture*>(&texture);
        if (!native || native->renderer.lock().get() != renderer.get())
            throw Err { "Texture belongs to a different graphics device" };
        return native->texture.get();
    }

    std::unique_ptr<TextureResource> SdlRenderDevice::loadTexture(const char* path) {
#if KIT2D_USE_SDL_IMAGE
        NativeTexture texture { IMG_LoadTexture(renderer.get(), path), SDL_DestroyTexture };
#else
        const std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> surface(SDL_LoadBMP(path), SDL_DestroySurface);
        if (!surface) throw Err { SDL_GetError() };
        NativeTexture texture { SDL_CreateTextureFromSurface(renderer.get(), surface.get()), SDL_DestroyTexture };
#endif
        if (!texture)
            throw Err { SDL_GetError() };
        checkSdl(SDL_SetTextureScaleMode(texture.get(), SDL_SCALEMODE_NEAREST));
        const Point size { texture->w, texture->h };
        return std::make_unique<SdlTexture>(size, std::move(texture), renderer);
    }

    std::unique_ptr<TextureResource> SdlRenderDevice::createSolidTexture(Point size, Color color) {
        NativeTexture texture {
            SDL_CreateTexture(
                renderer.get(), SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, size.x, size.y
            ),
            SDL_DestroyTexture
        };
        if (!texture)
            throw Err { SDL_GetError() };

        const auto previousTarget = SDL_GetRenderTarget(renderer.get());
        Color previousColor;
        checkSdl(SDL_GetRenderDrawColor(
            renderer.get(), &previousColor.r, &previousColor.g, &previousColor.b, &previousColor.a
        ));
        checkSdl(SDL_SetRenderTarget(renderer.get(), texture.get()));
        try {
            setColor(color);
            clear();
        } catch (...) {
            SDL_SetRenderTarget(renderer.get(), previousTarget);
            SDL_SetRenderDrawColor(
                renderer.get(), previousColor.r, previousColor.g, previousColor.b, previousColor.a
            );
            throw;
        }
        checkSdl(SDL_SetRenderTarget(renderer.get(), previousTarget));
        setColor(previousColor);
        return std::make_unique<SdlTexture>(size, std::move(texture), renderer);
    }

    std::unique_ptr<TextureResource> SdlRenderDevice::createRgbaTexture(Point size, const std::uint8_t* pixels, std::size_t pitch) {
        NativeTexture texture { SDL_CreateTexture(renderer.get(), SDL_PIXELFORMAT_RGBA32,
            SDL_TEXTUREACCESS_STATIC, size.x, size.y), SDL_DestroyTexture };
        if (!texture) throw Err { SDL_GetError() };
        checkSdl(SDL_UpdateTexture(texture.get(), nullptr, pixels, static_cast<int>(pitch)));
        checkSdl(SDL_SetTextureScaleMode(texture.get(), SDL_SCALEMODE_LINEAR));
        checkSdl(SDL_SetTextureBlendMode(texture.get(), SDL_BLENDMODE_BLEND));
        return std::make_unique<SdlTexture>(size, std::move(texture), renderer);
    }

    std::unique_ptr<TextureResource> SdlRenderDevice::createStreamingTexture(
        Point size, TextureFilter filter, BlendMode blend
    ) {
        NativeTexture texture { SDL_CreateTexture(renderer.get(), SDL_PIXELFORMAT_RGBA32,
            SDL_TEXTUREACCESS_STREAMING, size.x, size.y), SDL_DestroyTexture };
        if (!texture) throw Err { SDL_GetError() };
        checkSdl(SDL_SetTextureBlendMode(texture.get(), blend == BlendMode::Alpha ? SDL_BLENDMODE_BLEND : SDL_BLENDMODE_NONE));
        auto resource = std::make_unique<SdlTexture>(size, std::move(texture), renderer);
        setTextureFilter(*resource, filter);
        return resource;
    }

    void SdlRenderDevice::updateRgba(const TextureResource& texture, const std::uint8_t* pixels, std::size_t pitch) {
        checkSdl(SDL_UpdateTexture(nativeTexture(texture), nullptr, pixels, static_cast<int>(pitch)));
    }

    void SdlRenderDevice::updateRgbaRegion(const TextureResource& texture, const Rect& rect, const std::uint8_t* pixels, std::size_t pitch) {
        const SDL_Rect area { rect.x, rect.y, rect.width, rect.height };
        checkSdl(SDL_UpdateTexture(nativeTexture(texture), &area, pixels, static_cast<int>(pitch)));
    }

    void SdlRenderDevice::setTextureFilter(const TextureResource& texture, TextureFilter filter) {
        checkSdl(SDL_SetTextureScaleMode(nativeTexture(texture),
            filter == TextureFilter::Linear ? SDL_SCALEMODE_LINEAR : SDL_SCALEMODE_NEAREST));
    }

    void SdlRenderDevice::setLogicalSize(Point size) {
        checkSdl(SDL_SetRenderLogicalPresentation(renderer.get(), size.x, size.y, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    }

    Point SdlRenderDevice::getPhysicalOutputSize() const {
        Point size;
        checkSdl(SDL_GetRenderOutputSize(renderer.get(), &size.x, &size.y));
        return size;
    }

    Point SdlRenderDevice::getLogicalSize() const {
        Point size;
        SDL_RendererLogicalPresentation mode;
        checkSdl(SDL_GetRenderLogicalPresentation(renderer.get(), &size.x, &size.y, &mode));
        return mode == SDL_LOGICAL_PRESENTATION_DISABLED ? getOutputSize() : size;
    }

    void SdlRenderDevice::setTarget(const TextureResource* texture) {
        checkSdl(SDL_SetRenderTarget(renderer.get(), texture ? nativeTexture(*texture) : nullptr));
    }

    void SdlRenderDevice::setClipRect(const Rect* rect) {
        if (!rect) {
            checkSdl(SDL_SetRenderClipRect(renderer.get(), nullptr));
            return;
        }
        const SDL_Rect clip { rect->x, rect->y, rect->width, rect->height };
        checkSdl(SDL_SetRenderClipRect(renderer.get(), &clip));
    }

    void SdlRenderDevice::setColor(Color color) {
        checkSdl(SDL_SetRenderDrawColor(renderer.get(), color.r, color.g, color.b, color.a));
    }

    Point SdlRenderDevice::getOutputSize() const {
        Point size;
        checkSdl(SDL_GetCurrentRenderOutputSize(renderer.get(), &size.x, &size.y));
        return size;
    }

    void SdlRenderDevice::clear() {
        checkSdl(SDL_RenderClear(renderer.get()));
    }

    void SdlRenderDevice::drawTexture(
        const TextureResource& texture,
        const Rect& source,
        const Rect& destination
    ) {
        const auto src = renderRect(source);
        const auto dst = renderRect(destination);
        checkSdl(SDL_RenderTexture(renderer.get(), nativeTexture(texture), &src, &dst));
    }

    void SdlRenderDevice::drawGeometry(
        const TextureResource& texture,
        const Vertex* vertices,
        int vertexCount,
        const int* indices,
        int indexCount,
        BlendMode blendMode
    ) {
        if (!vertices || vertexCount < 0 || indexCount < 0 || (!indices && indexCount > 0))
            throw Err { "Invalid geometry buffer" };
        auto* native = nativeTexture(texture);
        nativeVertices.resize(static_cast<std::size_t>(vertexCount));
        for (int i = 0; i < vertexCount; ++i) {
            const auto& vertex = vertices[i];
            const auto& color = vertex.color;
            nativeVertices[i] = { { vertex.x, vertex.y },
                { color.r / 255.0f, color.g / 255.0f, color.b / 255.0f, color.a / 255.0f },
                { vertex.u, vertex.v } };
        }

        SDL_BlendMode previousBlendMode;
        checkSdl(SDL_GetTextureBlendMode(native, &previousBlendMode));
        const auto mode = blendMode == BlendMode::Alpha ? SDL_BLENDMODE_BLEND : SDL_BLENDMODE_NONE;
        checkSdl(SDL_SetTextureBlendMode(native, mode));
        if (!SDL_RenderGeometry(
                renderer.get(), native, nativeVertices.data(), vertexCount, indices, indexCount
            )) {
            const Err error { SDL_GetError() };
            if (!SDL_SetTextureBlendMode(native, previousBlendMode)) {
                throw Err { std::string(error.what()) +
                    "; restoring texture blending failed: " + SDL_GetError() };
            }
            throw error;
        }
        checkSdl(SDL_SetTextureBlendMode(native, previousBlendMode));
    }

    void SdlRenderDevice::drawPoint(int x, int y) {
        checkSdl(SDL_RenderPoint(renderer.get(), x, y));
    }

    void SdlRenderDevice::drawLine(
        int x1,
        int y1,
        int x2,
        int y2
    ) {
        checkSdl(SDL_RenderLine(renderer.get(), x1, y1, x2, y2));
    }

    void SdlRenderDevice::drawRect(const Rect& rect) {
        const auto native = renderRect(rect);
        checkSdl(SDL_RenderRect(renderer.get(), &native));
    }

    void SdlRenderDevice::fillRect(const Rect& rect) {
        const auto native = renderRect(rect);
        checkSdl(SDL_RenderFillRect(renderer.get(), &native));
    }

    void SdlRenderDevice::present() {
        checkSdl(SDL_RenderPresent(renderer.get()));
    }

}
