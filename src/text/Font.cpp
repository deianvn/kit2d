#include "kit2d/text/Font.hpp"

#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>

#include <cmath>
#include <cstring>
#include <stdexcept>

namespace kit2d {
    namespace {
        void validateSize(float size) {
            if (!std::isfinite(size) || size <= 0 || size > 1024)
                throw std::invalid_argument("Font pixel size must be in (0, 1024]");
        }
        using Surface = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;
    }

    struct Font::Impl {
        TTF_Font* font { nullptr };
        std::vector<TTF_Font*> fallbacks;

        Impl() {
            if (!TTF_Init()) throw std::runtime_error(SDL_GetError());
        }
        ~Impl() {
            // Close the parent first: it holds references to its fallbacks.
            if (font) TTF_CloseFont(font);
            for (auto* fallback : fallbacks) TTF_CloseFont(fallback);
            TTF_Quit();
        }
    };

    Font::Font(const char* path, float pixelSize) {
        validateSize(pixelSize);
        if (!path || !*path) throw std::invalid_argument("Font path is empty");
        impl = std::make_unique<Impl>();
        impl->font = TTF_OpenFont(path, pixelSize);
        if (!impl->font) throw std::runtime_error(SDL_GetError());
        // 72 dpi makes the requested size a pixel size on every platform.
        if (!TTF_SetFontSizeDPI(impl->font, pixelSize, 72, 72))
            throw std::runtime_error(SDL_GetError());
    }
    Font::~Font() = default;
    Font::Font(Font&&) noexcept = default;
    Font& Font::operator=(Font&&) noexcept = default;

    void Font::setPixelSize(float size) {
        validateSize(size);
        if (!impl) throw std::logic_error("Font has been moved");
        if (TTF_GetFontSize(impl->font) == size) return;
        if (!TTF_SetFontSizeDPI(impl->font, size, 72, 72))
            throw std::runtime_error(SDL_GetError());
        for (auto* fallback : impl->fallbacks)
            if (!TTF_SetFontSizeDPI(fallback, size, 72, 72)) throw std::runtime_error(SDL_GetError());
    }

    bool Font::addFallback(const char* path) {
        if (!impl || !path || !*path) return false;
        auto* fallback = TTF_OpenFont(path, TTF_GetFontSize(impl->font));
        if (!fallback) return false;
        if (!TTF_SetFontSizeDPI(fallback, TTF_GetFontSize(impl->font), 72, 72) ||
            !TTF_AddFallbackFont(impl->font, fallback)) {
            TTF_CloseFont(fallback);
            return false;
        }
        impl->fallbacks.push_back(fallback);
        return true;
    }

    bool Font::hasGlyph(char32_t codepoint) const {
        if (!impl) return false;
        if (TTF_FontHasGlyph(impl->font, static_cast<Uint32>(codepoint))) return true;
        for (auto* font : impl->fallbacks)
            if (TTF_FontHasGlyph(font, static_cast<Uint32>(codepoint))) return true;
        return false;
    }

    Point Font::measureUtf8(std::string_view text) const {
        if (!impl) throw std::logic_error("Font has been moved");
        Point size {};
        if (!text.empty() && !TTF_GetStringSize(impl->font, text.data(), text.size(), &size.x, &size.y))
            throw std::runtime_error(SDL_GetError());
        return size;
    }

    TextBitmap Font::renderUtf8(std::string_view text, int wrapWidth, Color color, TextAlignment alignment) {
        if (!impl) throw std::logic_error("Font has been moved");
        if (wrapWidth < 0 || wrapWidth > 16384) throw std::invalid_argument("Invalid text wrap width");
        if (text.empty()) return {};
        const auto align = alignment == TextAlignment::Center ? TTF_HORIZONTAL_ALIGN_CENTER
            : alignment == TextAlignment::Right ? TTF_HORIZONTAL_ALIGN_RIGHT : TTF_HORIZONTAL_ALIGN_LEFT;
        TTF_SetFontWrapAlignment(impl->font, align);
        Surface rendered(TTF_RenderText_Blended_Wrapped(impl->font, text.data(), text.size(),
            { color.r, color.g, color.b, color.a }, wrapWidth), SDL_DestroySurface);
        if (!rendered) throw std::runtime_error(SDL_GetError());
        Surface rgba(SDL_ConvertSurface(rendered.get(), SDL_PIXELFORMAT_RGBA32), SDL_DestroySurface);
        if (!rgba) throw std::runtime_error(SDL_GetError());
        TextBitmap result;
        result.width = rgba->w;
        result.height = rgba->h;
        result.rgbaPixels.resize(static_cast<std::size_t>(result.width) * result.height * 4);
        for (int y = 0; y < result.height; ++y)
            std::memcpy(result.rgbaPixels.data() + static_cast<std::size_t>(y) * result.width * 4,
                static_cast<const std::uint8_t*>(rgba->pixels) + static_cast<std::size_t>(y) * rgba->pitch,
                static_cast<std::size_t>(result.width) * 4);
        return result;
    }
}
