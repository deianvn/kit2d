#pragma once

#include "Graphics.hpp"

#include <array>
#include <cstdint>
#include <string>
#include <string_view>

namespace kit2d {
    char32_t decodeNextUtf8(std::string_view text, std::size_t& offset) noexcept;
    std::size_t countUtf8Codepoints(std::string_view text) noexcept;
    std::string truncateUtf8(std::string_view text, std::size_t maxCodepoints);
    char32_t fallbackCodepoint(char32_t codepoint) noexcept;
    const std::array<std::uint8_t, 7>& lookupGlyph5x7(char32_t codepoint) noexcept;

    class BitmapFont {
    public:
        static int measureWidth(std::string_view text, int scale) noexcept;
        static void drawText(
            Graphics& graphics,
            std::string_view text,
            int x,
            int y,
            int scale,
            std::uint8_t r,
            std::uint8_t g,
            std::uint8_t b,
            std::uint8_t a = 255
        );
        static void drawTextCentered(
            Graphics& graphics,
            std::string_view text,
            int centerX,
            int y,
            int scale,
            std::uint8_t r,
            std::uint8_t g,
            std::uint8_t b,
            std::uint8_t a = 255
        );

        // Atlas builders can draw individual glyphs with the current graphics color.
        static void drawGlyph(
            Graphics& graphics,
            char32_t codepoint,
            int x,
            int y,
            int scale = 1
        );
        static std::u32string_view extraCharacters() noexcept;
    };
}
