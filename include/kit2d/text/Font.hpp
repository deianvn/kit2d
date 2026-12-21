#ifndef KIT2D_TEXT_FONT_HPP
#define KIT2D_TEXT_FONT_HPP

#include "../core/RenderTypes.hpp"
#include "../core/Point.hpp"

#include <cstdint>
#include <memory>
#include <string_view>
#include <vector>

namespace kit2d {

    struct TextBitmap {
        int width { 0 };
        int height { 0 };
        // Straight-alpha RGBA8888, tightly packed with a top-left origin.
        std::vector<std::uint8_t> rgbaPixels;
    };

    enum class TextAlignment { Left, Center, Right };

    // Optional Kit2D::text module, backed by SDL3_ttf. No SDL types escape this API.
    // Create, use and destroy a font on the same thread. No window is required.
    class Font {
    public:
        explicit Font(const char* path, float pixelSize);
        ~Font();
        Font(Font&&) noexcept;
        Font& operator=(Font&&) noexcept;
        Font(const Font&) = delete;
        Font& operator=(const Font&) = delete;

        void setPixelSize(float pixelSize);
        bool addFallback(const char* path);
        bool hasGlyph(char32_t codepoint) const;
        Point measureUtf8(std::string_view text) const;
        TextBitmap renderUtf8(std::string_view text, int wrapWidth = 0,
                              Color color = { 255, 255, 255, 255 },
                              TextAlignment alignment = TextAlignment::Left);

    private:
        struct Impl;
        std::unique_ptr<Impl> impl;
    };

}

#endif
