#ifndef KIT2D_ASSET_JSON_HPP
#define KIT2D_ASSET_JSON_HPP

#include "kit2d/core/ImportLimits.hpp"

#include <cmath>
#include <cstdint>
#include <locale>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace kit2d::detail {

    struct AssetJson {
        using Array = std::vector<AssetJson>;
        using Object = std::map<std::string, AssetJson, std::less<>>;
        std::variant<std::monostate, bool, double, std::string, Array, Object> value;
    };

    class AssetJsonParser {
    public:
        explicit AssetJsonParser(std::string_view input, const ImportLimits& limits = {})
            : input(input), remaining(limits.jsonValues) {
            if (input.size() > limits.jsonBytes)
                fail("JSON exceeds byte budget");
        }

        AssetJson parse() {
            auto result = parseValue(0);
            if (peek() != '\0' || offset != input.size())
                fail("unexpected trailing data");
            return result;
        }

    private:
        std::string_view input;
        std::size_t remaining;
        std::size_t offset { 0 };

        [[noreturn]] void fail(const std::string& reason) const {
            throw std::invalid_argument {
                "JSON at byte " + std::to_string(offset) + ": " + reason
            };
        }

        char peek() {
            while (offset < input.size() && (input[offset] == ' ' || input[offset] == '\n' ||
                input[offset] == '\r' || input[offset] == '\t')) {
                ++offset;
            }
            return offset < input.size() ? input[offset] : '\0';
        }

        bool take(char token) {
            if (peek() != token)
                return false;
            ++offset;
            return true;
        }

        void expect(char token) {
            if (!take(token))
                fail(std::string("expected '") + token + "'");
        }

        char next() {
            if (offset == input.size())
                fail("unexpected end of input");
            return input[offset++];
        }

        AssetJson parseValue(int depth) {
            if (!remaining)
                fail("JSON exceeds value budget");
            --remaining;
            if (depth > 32)
                fail("nesting is too deep");
            switch (peek()) {
            case '{': {
                ++offset;
                AssetJson::Object result;
                if (!take('}')) {
                    do {
                        expect('"');
                        auto key = parseString();
                        expect(':');
                        auto value = parseValue(depth + 1);
                        if (!result.emplace(key, std::move(value)).second)
                            fail("duplicate object property '" + key + "'");
                    } while (take(','));
                    expect('}');
                }
                return { std::move(result) };
            }
            case '[': {
                ++offset;
                AssetJson::Array result;
                if (!take(']')) {
                    do {
                        result.push_back(parseValue(depth + 1));
                    } while (take(','));
                    expect(']');
                }
                return { std::move(result) };
            }
            case '"':
                ++offset;
                return { parseString() };
            case 'f':
                literal("false");
                return { false };
            case 't':
                literal("true");
                return { true };
            case 'n':
                literal("null");
                return {};
            default:
                return { parseNumber() };
            }
        }

        void literal(std::string_view word) {
            if (input.substr(offset, word.size()) != word)
                fail("invalid literal");
            offset += word.size();
        }

        static bool isDigit(char ch) {
            return ch >= '0' && ch <= '9';
        }

        bool digits() {
            const auto start = offset;
            while (offset < input.size() && isDigit(input[offset]))
                ++offset;
            return offset != start;
        }

        bool takeRaw(char token) {
            if (offset == input.size() || input[offset] != token)
                return false;
            ++offset;
            return true;
        }

        double parseNumber() {
            const auto start = offset;
            takeRaw('-');
            if (!takeRaw('0') && !digits())
                fail("expected a JSON value");
            if (takeRaw('.') && !digits())
                fail("expected fractional digits");
            if (takeRaw('e') || takeRaw('E')) {
                if (!takeRaw('+'))
                    takeRaw('-');
                if (!digits())
                    fail("expected exponent digits");
            }
            std::istringstream stream { std::string(input.substr(start, offset - start)) };
            stream.imbue(std::locale::classic());
            double value = 0.0;
            if (!(stream >> value) || !std::isfinite(value))
                fail("number is out of range");
            return value;
        }

        std::uint32_t hexCodeUnit() {
            std::uint32_t result = 0;
            for (int i = 0; i < 4; ++i) {
                const auto ch = next();
                result <<= 4;
                if (ch >= '0' && ch <= '9')
                    result += ch - '0';
                else if (ch >= 'a' && ch <= 'f')
                    result += ch - 'a' + 10;
                else if (ch >= 'A' && ch <= 'F')
                    result += ch - 'A' + 10;
                else
                    fail("invalid Unicode escape");
            }
            return result;
        }

        static void appendUtf8(std::string& out, std::uint32_t code) {
            if (code < 0x80) {
                out.push_back(static_cast<char>(code));
                return;
            }
            const auto count = code < 0x800 ? 2 : code < 0x10000 ? 3 : 4;
            const auto prefix = count == 2 ? 0xc0 : count == 3 ? 0xe0 : 0xf0;
            out.push_back(static_cast<char>(prefix | (code >> (6 * (count - 1)))));
            for (int i = count - 2; i >= 0; --i)
                out.push_back(static_cast<char>(0x80 | ((code >> (6 * i)) & 0x3f)));
        }

        std::uint32_t escapedCodePoint() {
            auto code = hexCodeUnit();
            if (code >= 0xd800 && code <= 0xdbff) {
                if (next() != '\\' || next() != 'u')
                    fail("expected a low surrogate");
                const auto low = hexCodeUnit();
                if (low < 0xdc00 || low > 0xdfff)
                    fail("invalid low surrogate");
                code = 0x10000 + ((code - 0xd800) << 10) + (low - 0xdc00);
            } else if (code >= 0xdc00 && code <= 0xdfff) {
                fail("unpaired low surrogate");
            }
            return code;
        }

        void appendRawUtf8(std::string& result, unsigned char first) {
            if (first < 0xc2 || first > 0xf4)
                fail("invalid UTF-8");
            const int length = first < 0xe0 ? 2 : first < 0xf0 ? 3 : 4;
            std::uint32_t code = first & (0x7f >> length);
            for (int i = 1; i < length; ++i) {
                const auto nextByte = static_cast<unsigned char>(next());
                if ((nextByte & 0xc0) != 0x80)
                    fail("invalid UTF-8 continuation");
                code = (code << 6) | (nextByte & 0x3f);
            }
            if ((length == 3 && code < 0x800) || (length == 4 && code < 0x10000) ||
                (code >= 0xd800 && code <= 0xdfff) || code > 0x10ffff)
                fail("invalid UTF-8 code point");
            appendUtf8(result, code);
        }

        std::string parseString() {
            std::string result;
            for (;;) {
                const auto ch = static_cast<unsigned char>(next());
                if (ch == '"')
                    return result;
                if (ch < 0x20)
                    fail("unescaped control character");
                if (ch >= 0x80) {
                    appendRawUtf8(result, ch);
                    continue;
                }
                if (ch != '\\') {
                    result.push_back(static_cast<char>(ch));
                    continue;
                }
                const auto escape = next();
                switch (escape) {
                case '"': case '\\': case '/': result += escape; break;
                case 'b': result += '\b'; break;
                case 'f': result += '\f'; break;
                case 'n': result += '\n'; break;
                case 'r': result += '\r'; break;
                case 't': result += '\t'; break;
                case 'u': appendUtf8(result, escapedCodePoint()); break;
                default: fail("invalid string escape");
                }
            }
        }
    };

}

#endif
