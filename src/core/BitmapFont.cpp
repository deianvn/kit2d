#include "kit2d/core/BitmapFont.hpp"
#include "Glyphs5x7.hpp"

#include <algorithm>

namespace kit2d {

    using detail::kFont5x7;
    using detail::kUnicodeGlyphs;
    using detail::UnicodeGlyph;

    std::u32string_view BitmapFont::extraCharacters() noexcept {
        static constexpr auto chars = [] {
            std::array<char32_t, std::size(kUnicodeGlyphs)> result {};
            for (std::size_t i = 0; i < result.size(); ++i)
                result[i] = kUnicodeGlyphs[i].codepoint;
            return result;
        }();
        return { chars.data(), chars.size() };
    }

    void BitmapFont::drawGlyph(
        Graphics& graphics,
        char32_t codepoint,
        int x,
        int y,
        int scale
    ) {
        const auto& rows = lookupGlyph5x7(codepoint);
        for (int row = 0; row < 7; ++row) {
            for (int col = 0; col < 5; ++col) {
                if (rows[row] & (1u << (4 - col)))
                    graphics.fillRect({ x + col * scale, y + row * scale, scale, scale });
            }
        }
    }

    char32_t decodeNextUtf8(std::string_view text, std::size_t& offset) noexcept {
        if (offset >= text.size()) {
            return 0;
        }
        const auto b0 = static_cast<unsigned char>(text[offset]);
        if (b0 < 0x80) {
            ++offset;
            return static_cast<char32_t>(b0);
        }
        if ((b0 & 0xE0) == 0xC0 && offset + 1 < text.size()) {
            const auto b1 = static_cast<unsigned char>(text[offset + 1]);
            if ((b1 & 0xC0) == 0x80) {
                const char32_t cp =
                    (static_cast<char32_t>(b0 & 0x1F) << 6) | static_cast<char32_t>(b1 & 0x3F);
                if (cp >= 0x80) {
                    offset += 2;
                    return cp;
                }
            }
        } else if ((b0 & 0xF0) == 0xE0 && offset + 2 < text.size()) {
            const auto b1 = static_cast<unsigned char>(text[offset + 1]);
            const auto b2 = static_cast<unsigned char>(text[offset + 2]);
            if ((b1 & 0xC0) == 0x80 && (b2 & 0xC0) == 0x80) {
                const char32_t cp = (static_cast<char32_t>(b0 & 0x0F) << 12) |
                    (static_cast<char32_t>(b1 & 0x3F) << 6) | static_cast<char32_t>(b2 & 0x3F);
                if (cp >= 0x800 && !(cp >= 0xD800 && cp <= 0xDFFF)) {
                    offset += 3;
                    return cp;
                }
            }
        } else if ((b0 & 0xF8) == 0xF0 && offset + 3 < text.size()) {
            const auto b1 = static_cast<unsigned char>(text[offset + 1]);
            const auto b2 = static_cast<unsigned char>(text[offset + 2]);
            const auto b3 = static_cast<unsigned char>(text[offset + 3]);
            if ((b1 & 0xC0) == 0x80 && (b2 & 0xC0) == 0x80 && (b3 & 0xC0) == 0x80) {
                const char32_t cp = (static_cast<char32_t>(b0 & 0x07) << 18) |
                    (static_cast<char32_t>(b1 & 0x3F) << 12) |
                    (static_cast<char32_t>(b2 & 0x3F) << 6) | static_cast<char32_t>(b3 & 0x3F);
                if (cp >= 0x10000 && cp <= 0x10FFFF) {
                    offset += 4;
                    return cp;
                }
            }
        }
        ++offset;
        return 0xFFFD;
    }

    std::size_t countUtf8Codepoints(std::string_view text) noexcept {
        std::size_t offset = 0;
        std::size_t count = 0;
        while (offset < text.size()) {
            (void)decodeNextUtf8(text, offset);
            ++count;
        }
        return count;
    }

    std::string truncateUtf8(std::string_view text, std::size_t maxCodepoints) {
        if (maxCodepoints == 0) {
            return {};
        }
        const std::size_t total = countUtf8Codepoints(text);
        if (total <= maxCodepoints) {
            return std::string(text);
        }

        const bool addEllipsis = maxCodepoints > 3;
        const std::size_t keep = addEllipsis ? (maxCodepoints - 3) : maxCodepoints;
        std::size_t offset = 0;
        std::size_t kept = 0;
        while (offset < text.size() && kept < keep) {
            (void)decodeNextUtf8(text, offset);
            ++kept;
        }
        std::string out(text.substr(0, offset));
        if (addEllipsis) {
            out += "...";
        }
        return out;
    }

    // Graceful ASCII fallback for typographic quotes, spaces, and Latin diacritics not explicitly in kUnicodeGlyphs.
    char32_t fallbackCodepoint(char32_t cp) noexcept {
        switch (cp) {
        case 0x00A0:
        case 0x2009:
        case 0x200A:
        case 0x202F:
            return U' ';
        case 0x2010:
        case 0x2011:
        case 0x2012:
        case 0x2212:
            return U'-';
        case 0x2018:
        case 0x2019:
        case 0x201A:
        case 0x2032:
            return U'\'';
        case 0x201C:
        case 0x201D:
        case 0x201E:
        case 0x2033:
            return U'"';
        case 0x00C0:
        case 0x00C1:
        case 0x00C2:
        case 0x00C3:
        case 0x00C5:
        case 0x0100:
        case 0x0102:
        case 0x0104:
            return U'A';
        case 0x00E0:
        case 0x00E1:
        case 0x00E2:
        case 0x00E3:
        case 0x00E5:
        case 0x0101:
        case 0x0103:
        case 0x0105:
            return U'a';
        case 0x00C7:
        case 0x0106:
        case 0x0108:
        case 0x010A:
        case 0x010C:
            return U'C';
        case 0x0107:
        case 0x0109:
        case 0x010B:
        case 0x010D:
            return U'c';
        case 0x00D0:
        case 0x010E:
        case 0x0110:
            return U'D';
        case 0x00F0:
        case 0x010F:
        case 0x0111:
            return U'd';
        case 0x00C8:
        case 0x00CA:
        case 0x00CB:
        case 0x0112:
        case 0x0114:
        case 0x0116:
        case 0x0118:
        case 0x011A:
            return U'E';
        case 0x00EA:
        case 0x00EB:
        case 0x0113:
        case 0x0115:
        case 0x0117:
        case 0x0119:
        case 0x011B:
            return U'e';
        case 0x011C:
        case 0x011E:
        case 0x0120:
        case 0x0122:
            return U'G';
        case 0x011D:
        case 0x011F:
        case 0x0121:
        case 0x0123:
            return U'g';
        case 0x0124:
        case 0x0126:
            return U'H';
        case 0x0125:
        case 0x0127:
            return U'h';
        case 0x00CC:
        case 0x00CD:
        case 0x00CE:
        case 0x00CF:
        case 0x0128:
        case 0x012A:
        case 0x012C:
        case 0x012E:
        case 0x0130:
            return U'I';
        case 0x00EC:
        case 0x00ED:
        case 0x00EE:
        case 0x00EF:
        case 0x0129:
        case 0x012B:
        case 0x012D:
        case 0x012F:
        case 0x0131:
            return U'i';
        case 0x0134:
            return U'J';
        case 0x0135:
            return U'j';
        case 0x0136:
            return U'K';
        case 0x0137:
            return U'k';
        case 0x0139:
        case 0x013B:
        case 0x013D:
        case 0x013F:
        case 0x0141:
            return U'L';
        case 0x013A:
        case 0x013C:
        case 0x013E:
        case 0x0140:
        case 0x0142:
            return U'l';
        case 0x0143:
        case 0x0145:
        case 0x0147:
            return U'N';
        case 0x0144:
        case 0x0146:
        case 0x0148:
            return U'n';
        case 0x00D2:
        case 0x00D3:
        case 0x00D4:
        case 0x00D5:
        case 0x00D8:
        case 0x014C:
        case 0x014E:
        case 0x0150:
            return U'O';
        case 0x00F2:
        case 0x00F3:
        case 0x00F4:
        case 0x00F5:
        case 0x00F8:
        case 0x014D:
        case 0x014F:
        case 0x0151:
            return U'o';
        case 0x0154:
        case 0x0156:
        case 0x0158:
            return U'R';
        case 0x0155:
        case 0x0157:
        case 0x0159:
            return U'r';
        case 0x015A:
        case 0x015C:
        case 0x015E:
        case 0x0160:
            return U'S';
        case 0x015B:
        case 0x015D:
        case 0x015F:
        case 0x0161:
            return U's';
        case 0x0162:
        case 0x0164:
        case 0x0166:
            return U'T';
        case 0x0163:
        case 0x0165:
        case 0x0167:
            return U't';
        case 0x00D9:
        case 0x00DA:
        case 0x00DB:
        case 0x0168:
        case 0x016A:
        case 0x016C:
        case 0x016E:
        case 0x0170:
        case 0x0172:
            return U'U';
        case 0x00F9:
        case 0x00FA:
        case 0x00FB:
        case 0x0169:
        case 0x016B:
        case 0x016D:
        case 0x016F:
        case 0x0171:
        case 0x0173:
            return U'u';
        case 0x0174:
            return U'W';
        case 0x0175:
            return U'w';
        case 0x00DD:
        case 0x0176:
        case 0x0178:
            return U'Y';
        case 0x00FD:
        case 0x00FF:
        case 0x0177:
            return U'y';
        case 0x0179:
        case 0x017B:
        case 0x017D:
            return U'Z';
        case 0x017A:
        case 0x017C:
        case 0x017E:
            return U'z';
        default:
            return cp;
        }
    }

    const std::array<std::uint8_t, 7>& lookupGlyph5x7(char32_t codepoint) noexcept {
        if (codepoint >= 32 && codepoint <= 126) {
            return kFont5x7[static_cast<std::size_t>(codepoint - 32)];
        }
        const auto* begin = std::begin(kUnicodeGlyphs);
        const auto* end = std::end(kUnicodeGlyphs);
        auto it = std::lower_bound(begin, end, codepoint, [](const UnicodeGlyph& g, char32_t cp) {
            return g.codepoint < cp;
        });
        if (it != end && it->codepoint == codepoint) {
            return it->rows;
        }
        const char32_t fb = fallbackCodepoint(codepoint);
        if (fb >= 32 && fb <= 126) {
            return kFont5x7[static_cast<std::size_t>(fb - 32)];
        }
        return kFont5x7[static_cast<std::size_t>('?' - 32)];
    }

    int BitmapFont::measureWidth(std::string_view text, int scale) noexcept {
        if (text.empty() || scale <= 0)
            return 0;
        const std::size_t count = countUtf8Codepoints(text);
        if (count == 0)
            return 0;
        return static_cast<int>(count) * 6 * scale - scale;
    }

    void BitmapFont::drawText(
        kit2d::Graphics& graphics,
        std::string_view text,
        int x,
        int y,
        int scale,
        std::uint8_t r,
        std::uint8_t g,
        std::uint8_t b,
        std::uint8_t a
    ) {
        if (text.empty() || scale <= 0)
            return;
        graphics.setColor(r, g, b, a);
        int cursorX = x;
        std::size_t offset = 0;
        while (offset < text.size()) {
            const char32_t cp = decodeNextUtf8(text, offset);
            if (cp != U' ' && cp != 0x00A0) {
                drawGlyph(graphics, cp, cursorX, y, scale);
            }
            cursorX += 6 * scale;
        }
    }

    void BitmapFont::drawTextCentered(
        kit2d::Graphics& graphics,
        std::string_view text,
        int centerX,
        int y,
        int scale,
        std::uint8_t r,
        std::uint8_t g,
        std::uint8_t b,
        std::uint8_t a
    ) {
        const int width = measureWidth(text, scale);
        drawText(graphics, text, centerX - width / 2, y, scale, r, g, b, a);
    }

} // namespace kit2d
