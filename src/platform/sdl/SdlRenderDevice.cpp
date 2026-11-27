#include "SdlRenderDevice.hpp"
#include "kit2d/core/Err.hpp"

#include <SDL_image.h>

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

        void checkSdl(int result) {
            if (result != 0)
                throw Err { SDL_GetError() };
        }

        SDL_Rect nativeRect(const Rect& rect) {
            return { rect.x, rect.y, rect.width, rect.height };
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
        NativeTexture texture { IMG_LoadTexture(renderer.get(), path), SDL_DestroyTexture };
        if (!texture)
            throw Err { IMG_GetError() };
        Point size;
        checkSdl(SDL_QueryTexture(texture.get(), nullptr, nullptr, &size.x, &size.y));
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

    void SdlRenderDevice::setTarget(const TextureResource* texture) {
        checkSdl(SDL_SetRenderTarget(renderer.get(), texture ? nativeTexture(*texture) : nullptr));
    }

    void SdlRenderDevice::setClipRect(const Rect* rect) {
        if (!rect) {
            checkSdl(SDL_RenderSetClipRect(renderer.get(), nullptr));
            return;
        }
        const auto clip = nativeRect(*rect);
        checkSdl(SDL_RenderSetClipRect(renderer.get(), &clip));
    }

    void SdlRenderDevice::setColor(Color color) {
        checkSdl(SDL_SetRenderDrawColor(renderer.get(), color.r, color.g, color.b, color.a));
    }

    Point SdlRenderDevice::getOutputSize() const {
        Point size;
        checkSdl(SDL_GetRendererOutputSize(renderer.get(), &size.x, &size.y));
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
        const auto src = nativeRect(source);
        const auto dst = nativeRect(destination);
        checkSdl(SDL_RenderCopy(renderer.get(), nativeTexture(texture), &src, &dst));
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
            nativeVertices[i] = { { vertex.x, vertex.y }, { color.r, color.g, color.b, color.a },
                { vertex.u, vertex.v } };
        }

        SDL_BlendMode previousBlendMode;
        checkSdl(SDL_GetTextureBlendMode(native, &previousBlendMode));
        const auto mode = blendMode == BlendMode::Alpha ? SDL_BLENDMODE_BLEND : SDL_BLENDMODE_NONE;
        checkSdl(SDL_SetTextureBlendMode(native, mode));
        if (SDL_RenderGeometry(
                renderer.get(), native, nativeVertices.data(), vertexCount, indices, indexCount
            ) != 0) {
            const Err error { SDL_GetError() };
            if (SDL_SetTextureBlendMode(native, previousBlendMode) != 0) {
                throw Err { std::string(error.what()) +
                    "; restoring texture blending failed: " + SDL_GetError() };
            }
            throw error;
        }
        checkSdl(SDL_SetTextureBlendMode(native, previousBlendMode));
    }

    void SdlRenderDevice::drawPoint(int x, int y) {
        checkSdl(SDL_RenderDrawPoint(renderer.get(), x, y));
    }

    void SdlRenderDevice::drawLine(
        int x1,
        int y1,
        int x2,
        int y2
    ) {
        checkSdl(SDL_RenderDrawLine(renderer.get(), x1, y1, x2, y2));
    }

    void SdlRenderDevice::drawRect(const Rect& rect) {
        const auto native = nativeRect(rect);
        checkSdl(SDL_RenderDrawRect(renderer.get(), &native));
    }

    void SdlRenderDevice::fillRect(const Rect& rect) {
        const auto native = nativeRect(rect);
        checkSdl(SDL_RenderFillRect(renderer.get(), &native));
    }

    void SdlRenderDevice::present() {
        SDL_RenderPresent(renderer.get());
    }

}
