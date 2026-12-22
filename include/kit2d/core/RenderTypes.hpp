#ifndef KIT2D_CORE_RENDER_TYPES_HPP
#define KIT2D_CORE_RENDER_TYPES_HPP

#include <cstdint>

namespace kit2d {

    struct Color {
        std::uint8_t r { 0 };
        std::uint8_t g { 0 };
        std::uint8_t b { 0 };
        std::uint8_t a { 255 };
    };

    // Screen position in pixels and normalized texture coordinates.
    struct Vertex {
        float x { 0.0f };
        float y { 0.0f };
        Color color;
        float u { 0.0f };
        float v { 0.0f };
    };

    enum class BlendMode { Opaque, Alpha };
    enum class TextureFilter { Nearest, Linear };

}

#endif
